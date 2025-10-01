#include "Thumbnail.h"
#include <glew/glew.h>

extern "C"
{
#include <libavutil/imgutils.h>
}


namespace app
{



	std::vector<Thumbnail> Thumbnail::Extract(int32 width, int32 height, int64 interval, FrameDecodingData& decoding)
	{
		std::vector<Thumbnail> thumbnails;

		if (!decoding.avFormatContext) return thumbnails;
		// Find the stream.
		if (decoding.avFormatContext->nb_streams < decoding.streamIndex) return thumbnails;


		int64 duration = TbToMs(decoding.avFormatContext->duration, decoding.avTimeBase);
		int32 err = 0;


		// Reserve packet and frame.
		AVPacket* pkt = av_packet_alloc();
		if (!pkt) return thumbnails;

		AVFrame* frame = av_frame_alloc();
		if (!frame)
		{
			av_packet_free(&pkt);
			return thumbnails;
		}

		// Seek once to the start of the video.
		err = av_seek_frame(decoding.avFormatContext, decoding.streamIndex, 0, AVSEEK_FLAG_BACKWARD);
		if (err)
		{
			av_frame_free(&frame);
			av_packet_free(&pkt);
			return thumbnails;
		}
		avcodec_flush_buffers(decoding.avCodecContext);

		// Prepare scaling and re-use buffer.
		SwsContext* sws = nullptr;
		//const AVPixelFormat srcFormat = static_cast<AVPixelFormat>(decoding.avCodecContext->pix_fmt);
		const AVPixelFormat dstFormat = AV_PIX_FMT_RGBA;

		// RGBA target buffer & linesizes; single allocation reused.
		std::vector<uint32> pixels;
		pixels.resize(uint64(width) * height);
		uint8* dstData[4] = { nullptr, nullptr, nullptr, nullptr };
		int      dstLinesize[4] = { 0,0,0,0 };
		av_image_fill_arrays(dstData, dstLinesize, (uint8*)pixels.data(), dstFormat, width, height, 1);

		// Sets properties for dropping non reference frames.
		auto set_fast_drop = [&]() {
			decoding.avCodecContext->skip_frame = AVDISCARD_NONREF;				// drop non-ref frames
			decoding.avCodecContext->skip_loop_filter = AVDISCARD_ALL;			 // fastest; restore near target
			decoding.avCodecContext->skip_idct = AVDISCARD_NONREF;
			};
		// Set properties for normal, full quality decoding.
		auto set_normal = [&]() {
			decoding.avCodecContext->skip_frame = AVDISCARD_DEFAULT;
			decoding.avCodecContext->skip_loop_filter = AVDISCARD_DEFAULT;
			decoding.avCodecContext->skip_idct = AVDISCARD_DEFAULT;
			};

		// Next frame to capture at ms.
		int64 nextCapture = 0;
		int64 lastFramePts = 0;

		// Forward decode to capture frames.
		while (!av_read_frame(decoding.avFormatContext, pkt))
		{

			// Check if packet is from the same stream.
			if (pkt->stream_index != decoding.streamIndex)
			{
				av_packet_unref(pkt);
				continue;
			}

			if (avcodec_send_packet(decoding.avCodecContext, pkt))
			{
				av_packet_unref(pkt);
				continue;
			}

			av_packet_unref(pkt);

			// Decode frames in packet.
			while (true)
			{
				err = avcodec_receive_frame(decoding.avCodecContext, frame);

				// End of data in packet.
				if (err == AVERROR(EAGAIN) || err == AVERROR_EOF)
					break;
				// Other error occured.
				if (err < 0)
					break;


				// Compute frame time.
				int64 pts = TbToMs(frame->best_effort_timestamp, decoding.avTimeBase);


				// Switch to full-quality decode inside warm-up window
				if (pts >= nextCapture - 300)
				{
					set_normal();
				}
				else
				{
					set_fast_drop();
				}

				// Lazy init SWS after first frame (source size/format known).
				if (!sws)
				{
					sws = sws_getCachedContext(nullptr,
						frame->width, frame->height, static_cast<AVPixelFormat>(decoding.avCodecContext->pix_fmt),
						width, height, dstFormat,
						SWS_FAST_BILINEAR, nullptr, nullptr, nullptr);

					if (!sws)
					{
						av_frame_unref(frame);
						av_frame_free(&frame);
						av_packet_free(&pkt);
						return thumbnails;
					}
				}

				// Capture if reached threshold. 
				if (pts >= nextCapture && nextCapture < duration)
				{
					// Scale pixels.
					sws_scale(sws, frame->data, frame->linesize, 0, frame->height, dstData, dstLinesize);

					// Create thumbnail.
					Thumbnail t{};

					t.width = width;
					t.height = height;
					t.pts = pts;
					// Copy pixels.
					t.pixels.resize(pixels.size(), 0);
					std::copy(pixels.begin(), pixels.end(), t.pixels.begin());

					t.CreateTexture();
					t.UploadToTexture();
					
					thumbnails.push_back(t);
					nextCapture = pts + interval;

					int64 ts = MsToTb(nextCapture, decoding.avTimeBase);
					err = av_seek_frame(decoding.avFormatContext, decoding.streamIndex, ts, AVSEEK_FLAG_BACKWARD);
					avcodec_flush_buffers(decoding.avCodecContext);
				}

				av_frame_unref(frame);

				if (nextCapture >= duration) break;
			}
		}

		if (sws) sws_freeContext(sws);
		av_frame_free(&frame);
		av_packet_free(&pkt);


		return thumbnails;
	}

	int64 Thumbnail::TbToMs(int64 ts, AVRational timebase)
	{
		return av_rescale_q(ts, timebase, { 1, 1000 });
	}

	int64 Thumbnail::MsToTb(int64 ts, AVRational timebase)
	{
		return av_rescale_q(ts, { 1, 1000 }, timebase);
	}

	void Thumbnail::CreateTexture()
	{
		glGenTextures(1, &textureHandle);
		glBindTexture(GL_TEXTURE_2D, textureHandle);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0,
			GL_RGBA, GL_UNSIGNED_BYTE, nullptr); // no data yet

		glBindTexture(GL_TEXTURE_2D, 0);
	}

	void Thumbnail::UploadToTexture()
	{
		glBindTexture(GL_TEXTURE_2D, textureHandle);
		glTexSubImage2D(GL_TEXTURE_2D, 0,
			0, 0, width, height,
			GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
		glBindTexture(GL_TEXTURE_2D, 0);
	}

}; // End of namespace app.