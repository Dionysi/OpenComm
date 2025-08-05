#include "VideoPlayer.h"

#include "core/error/FatalError.h"

extern "C" {
#include <libavformat/avformat.h>		// avformat_open_input, av_read_frame
#include <libavcodec/avcodec.h>			// avcodec_send_packet, avcodec_receive_frame
#include <libswresample/swresample.h>	// swr_alloc_set_opts, swr_convert
#include <libavutil/opt.h>				// av_opt_set
}

namespace app
{
	VideoPlayer::VideoPlayer(string path, FMOD::System& fmodSystem)
		: AudioPlayer(path, fmodSystem)
	{
		DecodeVideo(path);
	}

	void VideoPlayer::Update(uint64 pst)
	{
		AudioPlayer::Update(pst);
	}

	void VideoPlayer::Seek(uint64 pst)
	{
		AudioPlayer::Seek(pst);
	}

	void VideoPlayer::Play()
	{
		AudioPlayer::Play();
	}

	void VideoPlayer::Pause()
	{
		AudioPlayer::Pause();
	}

	void VideoPlayer::DecodeVideo(string path)
	{
		// Try to open the video file.
		AVFormatContext* avFmtCtx = avformat_alloc_context();

		if (!avFmtCtx)
		{
			ERROR("Failed to allocate resources for AVFormatContext");
			return;
		}
		
		if (avformat_open_input(&avFmtCtx, path.c_str(), NULL, NULL))
		{
			avformat_free_context(avFmtCtx);
			ERROR("Could not open file: %s", path.c_str());
			return;
		}

		// Find the first valid video stream in the file.
		int32 streamIndex = -1;
		AVCodecParameters* avCodecParams = nullptr;
		const AVCodec* avCodec = nullptr;

		for (int32 i = 0; i < avFmtCtx->nb_streams; i++)
		{
			AVStream* stream = avFmtCtx->streams[i];

			avCodecParams = stream->codecpar;
			avCodec = avcodec_find_decoder(avCodecParams->codec_id);

			// No decoder found for media.
			if (!avCodec) continue;


			// Video stream found.
			if (avCodecParams->codec_type == AVMediaType::AVMEDIA_TYPE_VIDEO)
			{
				streamIndex = i;
				break;
			}
		}
		
		// No video stream found. 
		if (streamIndex < 0)
		{
			avformat_close_input(&avFmtCtx);
			avformat_free_context(avFmtCtx);
			ERROR("File does not contain a valid video stream: %s", path.c_str());
			return;
		}

		// Setup the decoder for the video stream.
		AVCodecContext* avCodecContext = avcodec_alloc_context3(avCodec);

		if (!avCodecContext)
		{
			avformat_close_input(&avFmtCtx);
			avformat_free_context(avFmtCtx);
			ERROR("Failed to allocate AVCodecContext.");
			return;
		}

		if (avcodec_parameters_to_context(avCodecContext, avCodecParams))
		{
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&avFmtCtx);
			avformat_free_context(avFmtCtx);
			ERROR("Failed to extract parameters from AVCodecContext.");
			return;
		}

		if (avcodec_open2(avCodecContext, avCodec, NULL) < 0)
		{
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&avFmtCtx);
			avformat_free_context(avFmtCtx);
			ERROR("Could not open AVCodec.");
			return;
		}


		// Allocate memory for the packet and for the frame.
		AVPacket* packet = av_packet_alloc();
		if (!packet)
		{
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&avFmtCtx);
			avformat_free_context(avFmtCtx);
			ERROR("Failed to allocate memory for AVPacket.");
			return;
		}

		AVFrame* frame = av_frame_alloc();
		if (!frame)
		{
			av_packet_unref(packet);
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&avFmtCtx);
			avformat_free_context(avFmtCtx);
			ERROR("Failed to allocate memory for AVFrame.");
			return;
		}

		// Retrieve stream information.
		avformat_find_stream_info(avFmtCtx, NULL);

		// TODO: Set parameters for video data.

	}

	void VideoPlayer::Close()
	{
		AudioPlayer::Close();
	}

}; // End of namespace app.