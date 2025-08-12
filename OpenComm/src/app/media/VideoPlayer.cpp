#include "VideoPlayer.h"

#include "core/error/FatalError.h"

extern "C" {
#include <libavformat/avformat.h>		// avformat_open_input, av_read_frame
#include <libavcodec/avcodec.h>			// avcodec_send_packet, avcodec_receive_frame
#include <libswresample/swresample.h>	// swr_alloc_set_opts, swr_convert
#include <libavutil/opt.h>				// av_opt_set
#include <core/debug/Log.h>
}

#include <glew/glew.h>
#include <glm/common.hpp>

namespace app
{
	VideoPlayer::VideoPlayer(string path, FMOD::System& fmodSystem)
		: AudioPlayer(path, fmodSystem)
	{

		DecodeVideo(path);

		// Create the Render Texture.
		CreateRenderTexture();

		// Retrieve the first frame.
		ForceUpdate(0);
	}

	void VideoPlayer::Update(uint64 pts)
	{
		// Do not update if paused.
		if (m_Paused) return;

		AudioPlayer::Update(pts);

		// Do not update the next frame if the current frame is currently still ahead of the next frame.
		if (m_CurrentFramePresentationTime > pts) return;

		uint64 nextFramePst;
		// Try decode the next frame from the	 video. 
		if (!ExtractFrame(nextFramePst))
		{
			// Dereference the last AVFRame to prevent memory leaks.
			av_frame_unref(m_FrameDecodingData.avFrame);

			return;
		}

		// Decode the pixels for the new frame.
		if (!DecodePixels())
		{
			core::Debug::Log("Failed to decode pixels for the previously extracted frame: %llu", m_CurrentFramePresentationTime);

			// Dereference the last AVFRame to prevent memory leaks.
			av_frame_unref(m_FrameDecodingData.avFrame);

			return;
		}

		// Upload the pixel data to the texture for rendering.
		UploadFrameToTexture();

		// Update the current frame presentation time.
		m_CurrentFramePresentationTime =
			(nextFramePst * 1000 * m_FrameDecodingData.avTimeBase.num) /	// Scale the nextFramePst by the video's time base.
			(m_FrameDecodingData.avTimeBase.den);

		// Dereference the last AVFRame to prevent memory leaks.
		av_frame_unref(m_FrameDecodingData.avFrame);
	}

	void VideoPlayer::Play()
	{
		AudioPlayer::Seek(m_CurrentFramePresentationTime);
		AudioPlayer::Play();
	}

	bool VideoPlayer::Seek(uint64 pts)
	{
		
		// Convert the timestamp to time_base pst. 
		int64 tb = (pts * m_FrameDecodingData.avTimeBase.den) / (m_FrameDecodingData.avTimeBase.num * 1000);

		// Find the closest keyframe to the desired frame.
		if (av_seek_frame(m_FrameDecodingData.avFormatContext, m_FrameDecodingData.streamIndex, tb, AVSEEK_FLAG_BACKWARD) < 0)
		{
			core::Debug::Log("Failed to seek frame at time %llu", pts);
		}
		avcodec_flush_buffers(m_FrameDecodingData.avCodecContext);

		// Skip from the keyframe to the actual frame.
		int64 fts;
		uint64 nextFramePst = 0;

		while (1)
		{

			// Try extract the next frame.
			if (!ExtractFrame(nextFramePst)) break;

			// Compute next frame presentation time and convert to ms.
			fts = (1000 * m_FrameDecodingData.avFrame->best_effort_timestamp * m_FrameDecodingData.avTimeBase.num) / m_FrameDecodingData.avTimeBase.den;

			// Break if we found the correct frame.
			if (fts >= pts) break;

			// Dereference the frame to prevent memory leaks.
			av_frame_unref(m_FrameDecodingData.avFrame);
		}

		if (!DecodePixels())
		{
			av_frame_unref(m_FrameDecodingData.avFrame);
			return false;
		}

		// Upload the pixel data to the texture for rendering.
		UploadFrameToTexture();

		// Update the current frame presentation time.
		m_CurrentFramePresentationTime =
			(nextFramePst * 1000 * m_FrameDecodingData.avTimeBase.num) /	// Scale the nextFramePst by the video's time base.
			(m_FrameDecodingData.avTimeBase.den);

		av_frame_unref(m_FrameDecodingData.avFrame);

		// Seek audio.
		AudioPlayer::Seek(pts);
	}

	const VideoPlayerData& VideoPlayer::GetVideoPlayerData()
	{
		return m_VideoFrameData;
	}

	void VideoPlayer::DecodeVideo(string path)
	{
		// Try to open the video file.
		AVFormatContext* avFormatContext = avformat_alloc_context();

		if (!avFormatContext)
		{
			ERROR("Failed to allocate resources for AVFormatContext");
			return;
		}

		if (avformat_open_input(&avFormatContext, path.c_str(), NULL, NULL))
		{
			avformat_free_context(avFormatContext);
			ERROR("Could not open file: %s", path.c_str());
			return;
		}

		// Find the first valid video stream in the file.
		int32 streamIndex = -1;
		AVCodecParameters* avCodecParams = nullptr;
		const AVCodec* avCodec = nullptr;

		for (int32 i = 0; i < avFormatContext->nb_streams; i++)
		{
			AVStream* stream = avFormatContext->streams[i];

			avCodecParams = stream->codecpar;
			avCodec = avcodec_find_decoder(avCodecParams->codec_id);

			// No decoder found for media.
			if (!avCodec) continue;


			// Video stream found.
			if (avCodecParams->codec_type == AVMediaType::AVMEDIA_TYPE_VIDEO)
			{
				// Save meta data for video playback.
				m_VideoFrameData.duration = (float)(stream->duration * stream->time_base.num) / (float)stream->time_base.den;
				m_VideoFrameData.nbFrames = stream->nb_frames;
				m_VideoFrameData.frameRate = { stream->avg_frame_rate.num, stream->avg_frame_rate.den };

				// Save time base used for seeking in the video
				// (used for conversion of time in ms to video
				// time base). 
				m_FrameDecodingData.avTimeBase = stream->time_base;

				streamIndex = i;
				break;
			}
		}

		// No video stream found. 
		if (streamIndex < 0)
		{
			avformat_close_input(&avFormatContext);
			avformat_free_context(avFormatContext);
			ERROR("File does not contain a valid video stream: %s", path.c_str());
			return;
		}

		// Setup the decoder for the video stream.
		AVCodecContext* avCodecContext = avcodec_alloc_context3(avCodec);

		if (!avCodecContext)
		{
			avformat_close_input(&avFormatContext);
			avformat_free_context(avFormatContext);
			ERROR("Failed to allocate AVCodecContext.");
			return;
		}

		if (avcodec_parameters_to_context(avCodecContext, avCodecParams))
		{
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&avFormatContext);
			avformat_free_context(avFormatContext);
			ERROR("Failed to extract parameters from AVCodecContext.");
			return;
		}

		if (avcodec_open2(avCodecContext, avCodec, NULL) < 0)
		{
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&avFormatContext);
			avformat_free_context(avFormatContext);
			ERROR("Could not open AVCodec.");
			return;
		}


		// Allocate memory for the packet and for the frame.
		AVPacket* avPacket = av_packet_alloc();
		if (!avPacket)
		{
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&avFormatContext);
			avformat_free_context(avFormatContext);
			ERROR("Failed to allocate memory for AVPacket.");
			return;
		}

		AVFrame* avFrame = av_frame_alloc();
		if (!avFrame)
		{
			av_packet_unref(avPacket);
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&avFormatContext);
			avformat_free_context(avFormatContext);
			ERROR("Failed to allocate memory for AVFrame.");
			return;
		}

		// Retrieve stream information.
		avformat_find_stream_info(avFormatContext, NULL);

		// Set parameters for decoding state.
		m_FrameDecodingData.streamIndex = streamIndex;
		m_FrameDecodingData.avCodecContext = avCodecContext;
		m_FrameDecodingData.avFormatContext = avFormatContext;
		m_FrameDecodingData.avFrame = avFrame;
		m_FrameDecodingData.avPacket = avPacket;

		// Set parameters for video display data.
		m_VideoFrameData.frameWidth = avCodecParams->width;
		m_VideoFrameData.frameHeight = avCodecParams->height;
		m_VideoFrameData.pixelsRGBA.resize(avCodecParams->width * avCodecParams->height);
	}

	void VideoPlayer::Close()
	{
		AudioPlayer::Close();
	}

	bool VideoPlayer::ExtractFrame(uint64& pts)
	{
		// Indicates if we were able to extract the next frame.
		bool success = false;

		while (!av_read_frame(m_FrameDecodingData.avFormatContext, m_FrameDecodingData.avPacket))
		{
			// Ignore packets from other streams.
			if (m_FrameDecodingData.avPacket->stream_index != m_FrameDecodingData.streamIndex)
			{
				// Dereference the packet to prevent memory leaks.
				av_packet_unref(m_FrameDecodingData.avPacket);
				continue;
			}

			int32 response = avcodec_send_packet(m_FrameDecodingData.avCodecContext, m_FrameDecodingData.avPacket);
			if (response < 0)
			{
				int8 msg[64]; av_make_error_string((char*)msg, sizeof(msg), response);
				av_packet_unref(m_FrameDecodingData.avPacket);
				core::Debug::Log("Could not decode packet: %s", msg);
				return false;
			}

			// Fetch decoded frame.
			response = avcodec_receive_frame(m_FrameDecodingData.avCodecContext, m_FrameDecodingData.avFrame);
			if (response == AVERROR(EAGAIN) || response == AVERROR_EOF)
			{
				av_packet_unref(m_FrameDecodingData.avPacket);
				continue;
			}
			if (response < 0)
			{
				int8 msg[64]; av_make_error_string((char*)msg, sizeof(msg), response);
				av_packet_unref(m_FrameDecodingData.avPacket);
				core::Debug::Log("Could not receive frame: %s", msg);
				return false;
			}

			// Dereference packet such that its resources are "free" to use.
			av_packet_unref(m_FrameDecodingData.avPacket);
			success = true;
			break;
		}

		// Unable to extract the next frame.
		if (!success) return false;

		// Set the presentation timestamp.
		pts = m_FrameDecodingData.avFrame->best_effort_timestamp;

		return true;
	}

	bool VideoPlayer::DecodePixels()
	{
		// Construct the sws context if it does not yet exist.
		if (!m_FrameDecodingData.swsContext)
		{
			// Setup the video scaler to decode into raw video RGBA data.
			m_FrameDecodingData.swsContext = sws_getContext(
				// m_VideoData frame parameters.
				m_FrameDecodingData.avFrame->width, m_FrameDecodingData.avFrame->height, (AVPixelFormat)m_FrameDecodingData.avFrame->format,
				// Destination frame parameters.
				m_FrameDecodingData.avFrame->width, m_FrameDecodingData.avFrame->height, AV_PIX_FMT_RGBA,
				// Filter values.
				SWS_FAST_BILINEAR, NULL, NULL, NULL
			);

			if (!m_FrameDecodingData.swsContext)
			{
				core::Debug::Log("Failed to create SWS context for color space conversion");
				return false;
			}
		}


		// Extract pixels from frame.
		uint8* dstBufers[4] = { (uint8*)m_VideoFrameData.pixelsRGBA.data() , nullptr, nullptr, nullptr };
		int32 dstLineSize[4] = { m_VideoFrameData.frameWidth * 4, 0, 0, 0 };
		int32 outHSlice = sws_scale(m_FrameDecodingData.swsContext, m_FrameDecodingData.avFrame->data, m_FrameDecodingData.avFrame->linesize, 0, m_FrameDecodingData.avFrame->height, dstBufers, dstLineSize);

		return true;
	}

	void VideoPlayer::ForceUpdate(uint64 pts)
	{
		bool pausedPrev = m_Paused;
		m_Paused = false;

		Update(pts);

		m_Paused = pausedPrev;
	}

	void VideoPlayer::CreateRenderTexture()
	{
		glGenTextures(1, &m_VideoFrameData.textureHandle);
		glBindTexture(GL_TEXTURE_2D, m_VideoFrameData.textureHandle);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, m_VideoFrameData.frameWidth, m_VideoFrameData.frameHeight, 0,
			GL_RGBA, GL_UNSIGNED_BYTE, nullptr); // no data yet

		glBindTexture(GL_TEXTURE_2D, 0);
	}

	void VideoPlayer::UploadFrameToTexture()
	{
		glBindTexture(GL_TEXTURE_2D, m_VideoFrameData.textureHandle);
		glTexSubImage2D(GL_TEXTURE_2D, 0,
			0, 0, m_VideoFrameData.frameWidth, m_VideoFrameData.frameHeight,
			GL_RGBA, GL_UNSIGNED_BYTE, m_VideoFrameData.pixelsRGBA.data());
		glBindTexture(GL_TEXTURE_2D, 0);
	}

}; // End of namespace app.