#include "VideoPlayer.h"

#include "core/error/FatalError.h"

extern "C" {
#include <libavformat/avformat.h>		// avformat_open_input, av_read_frame
#include <libavcodec/avcodec.h>			// avcodec_send_packet, avcodec_receive_frame
#include <libswresample/swresample.h>	// swr_alloc_set_opts, swr_convert
#include <libavutil/opt.h>				// av_opt_set
}

#include "core/debug/Log.h"
#include <glew/glew.h>
#include <algorithm>


namespace app
{

	VideoPlayer::VideoPlayer(FrameDecodingData frameDecodingData, VideoPlayerData videoPlayerData, AudioData audioData)
		: AudioPlayer(audioData), m_FrameDecodingData(frameDecodingData), m_VideoPlayerData(videoPlayerData)
	{

		// Create the Render Texture.
		CreateRenderTexture(m_VideoPlayerData.textureHandle, m_VideoPlayerData.frameWidth, m_VideoPlayerData.frameHeight);

		// Retrieve the first frame.
		ForceUpdate(0);
	}

	std::unique_ptr<VideoPlayer> VideoPlayer::Create(string path)
	{
		AudioData audioData{ 0, 0, std::vector<int16>() };
		FrameDecodingData frameDecodingData{};
		VideoPlayerData videoPlayerData{};

		// Try to decode the audio data.
		if (!DecodeAudio(path, audioData))
		{
			return nullptr;
		}

		// Try to decode the video data.
		if (!SetupVideoDecoder(path, frameDecodingData, videoPlayerData))
		{
			return nullptr;
		}

		return Create(frameDecodingData, videoPlayerData, audioData);
	}

	std::unique_ptr<VideoPlayer> VideoPlayer::Create(FrameDecodingData& frameDecodingData, VideoPlayerData& videoPlayerData, AudioData& audioData)
	{
		return std::unique_ptr<VideoPlayer>(new VideoPlayer(frameDecodingData, videoPlayerData, audioData));
	}


	bool VideoPlayer::SetupVideoDecoder(string path, FrameDecodingData& frameDecodingData, VideoPlayerData& videoPlayerData)
	{
		// Try to open the video file.
		AVFormatContext* avFormatContext = avformat_alloc_context();

		if (!avFormatContext)
		{
			core::Debug::Log("Failed to allocate resources for AVFormatContext");
			return false;
		}

		if (avformat_open_input(&avFormatContext, path.c_str(), NULL, NULL))
		{
			avformat_free_context(avFormatContext);
			core::Debug::Log("Could not open file: %s", path.c_str());
			return false;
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
				videoPlayerData.duration = (float)(stream->duration * stream->time_base.num) / (float)stream->time_base.den;
				videoPlayerData.nbFrames = stream->nb_frames;
				videoPlayerData.frameRate = { stream->avg_frame_rate.num, stream->avg_frame_rate.den };

				// Save time base used for seeking in the video
				// (used for conversion of time in ms to video
				// time base (ticks)). 
				frameDecodingData.avTimeBase = stream->time_base;

				streamIndex = i;
				break;
			}
		}

		// No video stream found. 
		if (streamIndex < 0)
		{
			avformat_close_input(&avFormatContext);
			avformat_free_context(avFormatContext);
			core::Debug::Log("File does not contain a valid video stream: %s", path.c_str());
			return false;
		}

		// Setup the decoder for the video stream.
		AVCodecContext* avCodecContext = avcodec_alloc_context3(avCodec);
		avCodecContext->thread_type = FF_THREAD_FRAME | FF_THREAD_SLICE;
		avCodecContext->thread_count = std::max(2, (int32)std::thread::hardware_concurrency());

		if (!avCodecContext)
		{
			avformat_close_input(&avFormatContext);
			avformat_free_context(avFormatContext);
			core::Debug::Log("Failed to allocate AVCodecContext.");
			return false;
		}

		if (avcodec_parameters_to_context(avCodecContext, avCodecParams))
		{
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&avFormatContext);
			avformat_free_context(avFormatContext);
			core::Debug::Log("Failed to extract parameters from AVCodecContext.");
			return false;
		}

		if (avcodec_open2(avCodecContext, avCodec, NULL) < 0)
		{
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&avFormatContext);
			avformat_free_context(avFormatContext);
			core::Debug::Log("Could not open AVCodec.");
			return false;
		}


		// Allocate memory for the packet and for the frame.
		AVPacket* avPacket = av_packet_alloc();
		if (!avPacket)
		{
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&avFormatContext);
			avformat_free_context(avFormatContext);
			core::Debug::Log("Failed to allocate memory for AVPacket.");
			return false;
		}

		AVFrame* avFrame = av_frame_alloc();
		if (!avFrame)
		{
			av_packet_unref(avPacket);
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&avFormatContext);
			avformat_free_context(avFormatContext);
			core::Debug::Log("Failed to allocate memory for AVFrame.");
			return false;
		}

		// Retrieve stream information.
		avformat_find_stream_info(avFormatContext, NULL);

		// Set parameters for decoding state.
		frameDecodingData.streamIndex = streamIndex;
		frameDecodingData.avCodecContext = avCodecContext;
		frameDecodingData.avFormatContext = avFormatContext;
		frameDecodingData.avFrame = avFrame;
		frameDecodingData.avPacket = avPacket;

		// Set parameters for video display data.
		videoPlayerData.frameWidth = avCodecParams->width;
		videoPlayerData.frameHeight = avCodecParams->height;
		videoPlayerData.pixelsRGBA.resize(avCodecParams->width * avCodecParams->height);

		return true;
	}


	void VideoPlayer::Update(int64 pts)
	{
		AudioPlayer::Update(pts);


#ifndef VIDEO_PLAYER_MULTI_THREADED
		if (DecodeNextFrame(pts))
		{
			m_PixelBufferDirty = true;
		}
#endif

		UploadFrameToTexture();
	}

	void VideoPlayer::Play()
	{
		AudioPlayer::Play();
	}

	bool VideoPlayer::Seek(int64 pts)
	{
		// Seek video.
		if (!VideoSeek(pts))
		{
			return false;
		}

		// Upload pixels to texture.
		UploadFrameToTexture();

		// Seek audio.
		if (!AudioPlayer::Seek(pts))
		{
			return false;
		}

		return true;
	}

	void VideoPlayer::SetPlaybackOffset(int64 offset, bool seek)
	{
		AudioPlayer::SetPlaybackOffset(offset, seek);

		if (!seek) return;

		// Update the video player state according to the pts.
		if (VideoSeek(m_PrevPresentationTime))
		{
			// Upload pixels to texture.
			UploadFrameToTexture();
		}

	}


	void VideoPlayer::UpdateMultiThreaded(int64 pts)
	{
		AudioPlayer::Update(pts);

		if (DecodeNextFrame(pts))
		{
			m_PixelBufferDirty = true;
		}
	}


	bool VideoPlayer::DecodeNextFrame(int64 pts)
	{
		int64 presentationTime = pts + m_PlaybackOffset;

		// Do not update if paused.
		if (m_Paused) 
			return false;

		// Do not update the next frame if the current frame is currently still ahead of the next frame.
		if (m_CurrentFramePresentationTime > presentationTime)
		{
			return false;
		}

		int64 nextFramePst;
		// Try decode the next frame from the video. 
		if (!ExtractFrame(nextFramePst))
		{
			// Dereference the last AVFRame to prevent memory leaks.
			av_frame_unref(m_FrameDecodingData.avFrame);

			return false;
		}

		// Decode the pixels for the new frame.
		if (!DecodePixels())
		{
			core::Debug::Log("Failed to decode pixels for the previously extracted frame: %llu", m_CurrentFramePresentationTime);

			// Dereference the last AVFRame to prevent memory leaks.
			av_frame_unref(m_FrameDecodingData.avFrame);

			return false;
		}

		// Update the current frame presentation time.
		m_CurrentFramePresentationTime =
			(nextFramePst * 1000 * m_FrameDecodingData.avTimeBase.num) /	// Scale the nextFramePst by the video's time base.
			(m_FrameDecodingData.avTimeBase.den);

		// Dereference the last AVFRame to prevent memory leaks.
		av_frame_unref(m_FrameDecodingData.avFrame);

		return true;
	}

	void VideoPlayer::UploadFrameToTexture()
	{
		// Check for dirty pixel buffer.
		if (!m_PixelBufferDirty) return;

		// Upload the pixel data to the texture for rendering.
		UploadFrameToTexture(m_VideoPlayerData.textureHandle, m_VideoPlayerData.frameWidth, m_VideoPlayerData.frameHeight, m_VideoPlayerData.pixelsRGBA);
		// Buffer was uploaded to device. Host buffer not dirty anymore.
		m_PixelBufferDirty = false;
	}


	const VideoPlayerData& VideoPlayer::videoPlayerData()
	{
		return m_VideoPlayerData;
	}

	std::vector<Thumbnail> VideoPlayer::ExtractThumbnails(uint32 width, uint32 height, int64 interval)
	{
		//// Prepare the thumbnails container.
		//std::vector<Thumbnail> thumbnails;

		// Scale desired width and height based on the video's original aspect ratio.
		// Find the largest size for the desired width and height that fit in the "box"
		// defined by the parameters.
		float32 scale = std::min((float32)width / (float32)m_VideoPlayerData.frameWidth, (float32)height / (float32)m_VideoPlayerData.frameHeight);
		width = uint32((float32)m_VideoPlayerData.frameWidth * scale);
		height = uint32((float32)m_VideoPlayerData.frameHeight * scale);

		// Backup the original pts.
		int64 checkpoint = m_PrevPresentationTime;

		std::vector<Thumbnail> thumbnails = Thumbnail::Extract(width, height, interval, m_FrameDecodingData);

		Seek(checkpoint);

		return thumbnails;

		//// Calculate the ideal frame duration.
		//float32 frameduration = 1000.0f * (float32)m_VideoPlayerData.frameRate.den / (float32)m_VideoPlayerData.frameRate.num;
		//// Last frame is at:
		//int64 finalFramePTS = int64(frameduration * float32(m_VideoPlayerData.nbFrames - 1));

		//// Setup the video scaler to decode into raw video RGBA data within the 
		//// thumbnail frame dimensions. Is set up in the decoding loop.
		//SwsContext* swscontext = nullptr;

		///*
		//* Trimmed version of the VideoPlayer's seek function.
		//* The frame's presentation time is retrieved via the
		//* fpts parameter.
		//*/
		//auto seek = [&](int64 pts, int64& fpts)
		//	{
		//		pts = std::min(pts, finalFramePTS);

		//		// Convert the timestamp to time_base pst. 
		//		int64 tb = (pts * m_FrameDecodingData.avTimeBase.den) / (m_FrameDecodingData.avTimeBase.num * 1000);

		//		// Find the closest keyframe to the desired frame.
		//		if (av_seek_frame(m_FrameDecodingData.avFormatContext, m_FrameDecodingData.streamIndex, tb, AVSEEK_FLAG_BACKWARD) < 0)
		//		{
		//			core::Debug::Log("Failed to seek frame at time %llu", pts);
		//			return false;
		//		}
		//		avcodec_flush_buffers(m_FrameDecodingData.avCodecContext);

		//		// Skip from the keyframe to the actual frame.
		//		int64 fts;
		//		int64 nextFramePst = 0;

		//		while (1)
		//		{

		//			// Try extract the next frame.
		//			if (!ExtractFrame(nextFramePst)) break;

		//			// Compute next frame presentation time and convert to ms.
		//			fts = (1000 * m_FrameDecodingData.avFrame->best_effort_timestamp * m_FrameDecodingData.avTimeBase.num) / m_FrameDecodingData.avTimeBase.den;

		//			// Break if we found the correct frame.
		//			if (fts >= pts) break;

		//			// Dereference the frame to prevent memory leaks.
		//			av_frame_unref(m_FrameDecodingData.avFrame);
		//		}


		//		// Update the current frame presentation time.
		//		fpts =
		//			(nextFramePst * 1000 * m_FrameDecodingData.avTimeBase.num) /	// Scale the nextFramePst by the video's time base.
		//			(m_FrameDecodingData.avTimeBase.den);


		//		return true;
		//	};

		///*
		//* Decodes the pixels from the last frame. The raw 32-bit rgba
		//* pixel values are returned in the pixels vector.
		//*/
		//auto decode = [&](std::vector<uint32>& pixels)
		//	{
		//		if (pixels.size() != width * height)
		//		{
		//			pixels.resize(width * height);
		//		}

		//		// Extract pixels from frame.
		//		uint8* dstBufers[4] = { (uint8*)pixels.data() , nullptr, nullptr, nullptr };
		//		int32 dstLineSize[4] = { width * 4, 0, 0, 0 };
		//		int32 outHSlice = sws_scale(swscontext, m_FrameDecodingData.avFrame->data, m_FrameDecodingData.avFrame->linesize, 0, m_FrameDecodingData.avFrame->height, dstBufers, dstLineSize);

		//		return true;
		//	};

		//std::vector<uint32> pixels;
		//pixels.resize(width * height);

		//// Seek to each of the thumbnail frams.
		//int64 duration = int64(m_VideoPlayerData.duration * 1000.0f);
		//for (int64 pts = 0; pts < duration; pts += interval)
		//{
		//	int64 fpts;
		//	// Seek to the correct frame.
		//	if (!seek(pts, fpts))
		//	{
		//		continue;
		//	}

		//	if (!swscontext)
		//	{
		//		swscontext = sws_getContext
		//		(

		//			// m_VideoData frame parameters.
		//			m_FrameDecodingData.avFrame->width, m_FrameDecodingData.avFrame->height, (AVPixelFormat)m_FrameDecodingData.avFrame->format,
		//			// Destination frame parameters.
		//			width, height, AV_PIX_FMT_RGBA,
		//			// Filter values.
		//			SWS_FAST_BILINEAR, NULL, NULL, NULL
		//		);
		//	}

		//	// Decode the pixels of the frame.
		//	if (!decode(pixels))
		//	{
		//		av_frame_unref(m_FrameDecodingData.avFrame);
		//		continue;
		//	}

		//	// Construct the thumbnail.
		//	Thumbnail thumbnail;
		//	thumbnail.width = width;
		//	thumbnail.height = height;
		//	thumbnail.pts = fpts;

		//	// Create the render texture for the thumbnail and upload pixel data to device.
		// CreateRenderTexture(thumbnail.textureHandle, width, height);
		//	UploadFrameToTexture(thumbnail.textureHandle, width, height, pixels);

		//	// Add thumbnail to list.
		//	thumbnails.push_back(thumbnail);

		//	av_frame_unref(m_FrameDecodingData.avFrame);
		//}

		//sws_freeContext(swscontext);

		//// Seek back to the checkpoint to restore the original state of the video player.
		//Seek(checkpoint);

		//return thumbnails;
	}


	void VideoPlayer::Close()
	{
		AudioPlayer::Close();
	}


	bool VideoPlayer::ExtractFrame(int64& pts)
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
			m_FrameDecodingData.swsContext = sws_getContext
			(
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
		uint8* dstBuffers[4] = { (uint8*)m_VideoPlayerData.pixelsRGBA.data() , nullptr, nullptr, nullptr };
		int32 dstLineSize[4] = { m_VideoPlayerData.frameWidth * 4, 0, 0, 0 };
		int32 outHSlice = sws_scale(m_FrameDecodingData.swsContext, m_FrameDecodingData.avFrame->data, m_FrameDecodingData.avFrame->linesize, 0, m_FrameDecodingData.avFrame->height, dstBuffers, dstLineSize);

		return true;
	}

	int64 VideoPlayer::FinalFramePts()
	{
		// Calculate the ideal frame duration.
		float32 frameduration = 1000.0f * (float32)m_VideoPlayerData.frameRate.den / (float32)m_VideoPlayerData.frameRate.num;
		// Last frame is at:
		return int64(frameduration * float32(m_VideoPlayerData.nbFrames - 1));
	}


	void VideoPlayer::ForceUpdate(int64 pts)
	{
		bool pausedPrev = m_Paused;
		m_Paused = false;

		Update(pts);

		m_Paused = pausedPrev;
	}

	void VideoPlayer::CreateRenderTexture(uint32& handle, uint32 width, uint32 height)
	{
		glGenTextures(1, &handle);
		glBindTexture(GL_TEXTURE_2D, handle);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0,
			GL_RGBA, GL_UNSIGNED_BYTE, nullptr); // no data yet

		glBindTexture(GL_TEXTURE_2D, 0);
	}

	void VideoPlayer::UploadFrameToTexture(uint32& handle, uint32 width, uint32 height, std::vector<uint32> pixels)
	{
		glBindTexture(GL_TEXTURE_2D, handle);
		glTexSubImage2D(GL_TEXTURE_2D, 0,
			0, 0, width, height,
			GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
		glBindTexture(GL_TEXTURE_2D, 0);
	}


	bool VideoPlayer::VideoSeek(int64 pts)
	{
		// Update pts according to playback offset.
		int64 presentationTime = pts + m_PlaybackOffset;

		presentationTime = std::clamp(presentationTime, 0ll, FinalFramePts());

		// Convert the timestamp to time_base pst. 
		int64 tb = PtsToTimeBase(presentationTime);

		// Find the closest keyframe to the desired frame.
		if (av_seek_frame(m_FrameDecodingData.avFormatContext, m_FrameDecodingData.streamIndex, tb, AVSEEK_FLAG_BACKWARD) < 0)
		{
			core::Debug::Log("Failed to seek frame at time %llu", presentationTime);
			return false;
		}
		avcodec_flush_buffers(m_FrameDecodingData.avCodecContext);

		// Skip from the keyframe to the actual frame.
		int64 fts;
		int64 nextFramePts = 0;

		while (1)
		{

			// Try extract the next frame.
			if (!ExtractFrame(nextFramePts)) break;

			// Compute next frame presentation time and convert to ms.
			fts = (1000 * m_FrameDecodingData.avFrame->best_effort_timestamp * m_FrameDecodingData.avTimeBase.num) / m_FrameDecodingData.avTimeBase.den;

			// Break if we found the correct frame.
			if (fts >= presentationTime) break;

			// Dereference the frame to prevent memory leaks.
			av_frame_unref(m_FrameDecodingData.avFrame);
		}

		presentationTime = pts + m_PlaybackOffset;

		// Check if outside of video duration.
		if (presentationTime < 0 || presentationTime >(FinalFramePts() + 1))
		{
			ClearPixelBuffer();
			m_CurrentFramePresentationTime = (presentationTime < 0) ? 0 : FinalFramePts();
		}
		// Decode pixels only if we sought within the video duration.
		else
		{
			if (!DecodePixels())
			{
				av_frame_unref(m_FrameDecodingData.avFrame);
				return false;
			}

			// Upload pixel buffer to device on the next tick.
			m_PixelBufferDirty = true;

			// Update the current frame presentation time.
			m_CurrentFramePresentationTime = TimeBaseToPts(nextFramePts); // Scale the nextFramePst by the video's time base.
		}

		av_frame_unref(m_FrameDecodingData.avFrame);

		return true;
	}

	inline int64 VideoPlayer::TimeBaseToPts(int64 tb)
	{
		return (tb * 1000 * m_FrameDecodingData.avTimeBase.num) / (m_FrameDecodingData.avTimeBase.den);
	}

	inline int64 VideoPlayer::PtsToTimeBase(int64 pts)
	{
		return (pts * m_FrameDecodingData.avTimeBase.den) / (m_FrameDecodingData.avTimeBase.num * 1000);
	}

	void VideoPlayer::ClearPixelBuffer()
	{
		std::fill(m_VideoPlayerData.pixelsRGBA.begin(), m_VideoPlayerData.pixelsRGBA.end(), 0);
		m_PixelBufferDirty = true;
	}

}; // End of namespace app.