#include "VideoDecoder.h"
#include "core/debug/Log.h"
#include <algorithm>
#include <glew/glew.h>

namespace app
{

	// Static create functions.

	std::unique_ptr<VideoDecoder> VideoDecoder::Create(string path)
	{
		FrameDecodingData frameDecodingData{};
		FrameDisplayData videoPlayerData{};

		// Setup video decoding data.
		if (SetupVideoDecoder(path, frameDecodingData, videoPlayerData))
		{
			// Construct decoder.
			return std::unique_ptr<VideoDecoder>(new VideoDecoder(frameDecodingData, videoPlayerData));
		}

		// Failure to setup decoder.
		return nullptr;
	}

	bool VideoDecoder::SetupVideoDecoder(string path, FrameDecodingData& frameDecodingData, FrameDisplayData& frameDisplayData)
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

		// Retrieve stream information.
		if (avformat_find_stream_info(avFormatContext, NULL) < 0)
		{
			avformat_free_context(avFormatContext);
			avformat_close_input(&avFormatContext);
			core::Debug::Log("Could not find stream info.");;
			return false;
		}


		AVCodecParameters* avCodecParams = nullptr;
		const AVCodec* avCodec = nullptr;

		// Find a valid video stream in the file.
		int32 streamIndex = av_find_best_stream(avFormatContext, AVMEDIA_TYPE_VIDEO, -1, -1, &avCodec, 0);
		if (streamIndex < 0)
		{
			avformat_close_input(&avFormatContext);
			avformat_free_context(avFormatContext);

			return false;
		}

		// Setup codec params.
		AVStream* avStream = avFormatContext->streams[streamIndex];
		avCodecParams = avStream->codecpar;
		avCodec = avcodec_find_decoder(avCodecParams->codec_id);

		// Save meta data for video playback.
		frameDisplayData.duration = (1000 * avStream->duration * avStream->time_base.num) / (float)avStream->time_base.den;
		frameDisplayData.nbFrames = avStream->nb_frames;
		frameDisplayData.frameRate = { avStream->avg_frame_rate.num, avStream->avg_frame_rate.den };

		// Save time base used for seeking in the video
		// (used for conversion of time in ms to video
		// time base (ticks)). 
		frameDecodingData.avTimeBase = avStream->time_base;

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

		// Set parameters for decoding state.
		frameDecodingData.streamIndex = streamIndex;
		frameDecodingData.avCodecContext = avCodecContext;
		frameDecodingData.avFormatContext = avFormatContext;
		frameDecodingData.avFrame = avFrame;
		frameDecodingData.avPacket = avPacket;

		// Set parameters for video display data.
		frameDisplayData.frameWidth = avCodecParams->width;
		frameDisplayData.frameHeight = avCodecParams->height;
		frameDisplayData.pixelsRGBA.resize(avCodecParams->width * avCodecParams->height);

		return true;
	}

	VideoDecoder::~VideoDecoder()
	{
		m_FrameDecodingData.FreeResources();
	}


	// Public functions.

	void VideoDecoder::Update(int64 pts)
	{
		// Do not update the next frame if the current frame is currently still ahead of the next frame.
		if (m_CurrentPts > pts) return;

		// Decode the next frame.
		if (!DecodeNextFrame()) return;

		// Upload pixels to render texture.
		UploadFrameToTexture(
			m_FrameDisplayData.textureHandle,
			m_FrameDisplayData.frameWidth,
			m_FrameDisplayData.frameHeight,
			m_FrameDisplayData.pixelsRGBA);
	}

	bool VideoDecoder::Seek(int64 pts)
	{
		pts = std::clamp(pts, 0ll, FinalFramePts());

		// Convert the timestamp to time_base pst. 
		int64 tb = PtsToTimeBase(pts);

		// Find the closest keyframe to the desired frame.
		if (av_seek_frame(m_FrameDecodingData.avFormatContext, m_FrameDecodingData.streamIndex, tb, AVSEEK_FLAG_BACKWARD) < 0)
		{
			core::Debug::Log("Failed to seek frame at time %llu", pts);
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
			if (fts >= pts) break;

			// Dereference the frame to prevent memory leaks.
			av_frame_unref(m_FrameDecodingData.avFrame);
		}

		// Check if outside of video duration.
		if (pts < 0 || pts >= FinalFramePts())
		{
			ClearPixelBuffer();
			m_CurrentPts = (pts < 0) ? 0 : FinalFramePts();
		}
		// Decode pixels only if we sought within the video duration.
		else
		{
			if (!ExtractPixelsFromLastFrame())
			{
				av_frame_unref(m_FrameDecodingData.avFrame);
				return false;
			}

			// Update the current frame presentation time.
			m_CurrentPts = TimeBaseToPts(nextFramePts); // Scale the nextFramePst by the video's time base.
		}

		av_frame_unref(m_FrameDecodingData.avFrame);

		UploadFrameToTexture(m_FrameDisplayData.textureHandle, m_FrameDisplayData.frameWidth, m_FrameDisplayData.frameHeight, m_FrameDisplayData.pixelsRGBA);

		return true;
	}

	int64 VideoDecoder::GetVideoDuration() const
	{
		return m_FrameDisplayData.duration;
	}

	const FrameDisplayData& VideoDecoder::GetFrameDisplayData() const
	{
		return m_FrameDisplayData;
	}


	// Private functions.

	VideoDecoder::VideoDecoder(FrameDecodingData frameDecodingData, FrameDisplayData frameDisplayData)
		: m_FrameDecodingData(frameDecodingData), m_FrameDisplayData(frameDisplayData)
	{
		// Create the Render Texture.
		CreateRenderTexture(m_FrameDisplayData.textureHandle, m_FrameDisplayData.frameWidth, m_FrameDisplayData.frameHeight);

		// Decode the first frame.
		Update(0);
	}


	// Frame decoding functions.

	bool VideoDecoder::DecodeNextFrame()
	{

		int64 nextFramePst;
		// Try decode the next frame from the video. 
		if (!ExtractFrame(nextFramePst))
		{
			// Dereference the last AVFRame to prevent memory leaks.
			av_frame_unref(m_FrameDecodingData.avFrame);

			return false;
		}

		// Decode the pixels for the new frame.
		if (!ExtractPixelsFromLastFrame())
		{
			core::Debug::Log("Failed to decode pixels for the previously extracted frame: %llu", m_CurrentPts);

			// Dereference the last AVFRame to prevent memory leaks.
			av_frame_unref(m_FrameDecodingData.avFrame);

			return false;
		}

		// Update the current frame presentation time.
		m_CurrentPts =
			(nextFramePst * 1000 * m_FrameDecodingData.avTimeBase.num) /	// Scale the nextFramePst by the video's time base.
			(m_FrameDecodingData.avTimeBase.den);

		// Dereference the last AVFRame to prevent memory leaks.
		av_frame_unref(m_FrameDecodingData.avFrame);

		return true;
	}

	bool VideoDecoder::ExtractFrame(int64& pts)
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

	bool VideoDecoder::ExtractPixelsFromLastFrame()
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
		uint8* dstBuffers[4] = { (uint8*)m_FrameDisplayData.pixelsRGBA.data() , nullptr, nullptr, nullptr };
		int32 dstLineSize[4] = { m_FrameDisplayData.frameWidth * 4, 0, 0, 0 };
		int32 outHSlice = sws_scale(m_FrameDecodingData.swsContext, m_FrameDecodingData.avFrame->data, m_FrameDecodingData.avFrame->linesize, 0, m_FrameDecodingData.avFrame->height, dstBuffers, dstLineSize);

		return true;
	}


	// Utility functions.

	int64 VideoDecoder::FinalFramePts()
	{
		// Calculate the ideal frame duration.
		float32 frameduration = 1000.0f * (float32)m_FrameDisplayData.frameRate.den / (float32)m_FrameDisplayData.frameRate.num;
		// Compute last frame from ideal frame duration.
		return int64(frameduration * float32(m_FrameDisplayData.nbFrames - 1));
	}

	void VideoDecoder::CreateRenderTexture(uint32& handle, uint32 width, uint32 height)
	{
		glGenTextures(1, &handle);
		glBindTexture(GL_TEXTURE_2D, handle);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0,
			GL_RGBA, GL_UNSIGNED_BYTE, nullptr); // no data yet

		glBindTexture(GL_TEXTURE_2D, 0);
	}

	void VideoDecoder::UploadFrameToTexture(uint32& handle, uint32 width, uint32 height, std::vector<uint32> pixels)
	{
		glBindTexture(GL_TEXTURE_2D, handle);
		glTexSubImage2D(GL_TEXTURE_2D, 0,
			0, 0, width, height,
			GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
		glBindTexture(GL_TEXTURE_2D, 0);
	}


	inline int64 VideoDecoder::TimeBaseToPts(int64 tb)
	{
		return (tb * 1000 * m_FrameDecodingData.avTimeBase.num) / (m_FrameDecodingData.avTimeBase.den);
	}

	inline int64 VideoDecoder::PtsToTimeBase(int64 pts)
	{
		return (pts * m_FrameDecodingData.avTimeBase.den) / (m_FrameDecodingData.avTimeBase.num * 1000);
	}


	void VideoDecoder::ClearPixelBuffer()
	{
		std::fill(m_FrameDisplayData.pixelsRGBA.begin(), m_FrameDisplayData.pixelsRGBA.end(), 0);
		UploadFrameToTexture(m_FrameDisplayData.textureHandle, m_FrameDisplayData.frameWidth, m_FrameDisplayData.frameHeight, m_FrameDisplayData.pixelsRGBA);
	}

}; // End of namespace app.