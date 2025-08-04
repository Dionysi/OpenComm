#include "AudioPlayer.h"
#include "core/debug/Log.h"

extern "C" {
#include <libavformat/avformat.h>		// avformat_open_input, av_read_frame
#include <libavcodec/avcodec.h>			// avcodec_send_packet, avcodec_receive_frame
#include <libswresample/swresample.h>	// swr_alloc_set_opts, swr_convert
#include <libavutil/opt.h>				// av_opt_set
}


#include "core/error/FatalError.h"
#include <vector>

namespace app
{
	AudioPlayer::AudioPlayer(string path, FMOD::System& fmodSystem)
	{
		Open(path);
		CreateSoundAndAudioChannel(fmodSystem);

		// Set paused initially to true.
		m_Paused = true;
	}

	void AudioPlayer::Update(uint64 pst)
	{
		// Do nothing for audio players. 
		// They are updated automatically via the FMOD audio player.
	}

	void AudioPlayer::Seek(uint64 pst)
	{
		// Set position for audio.
		m_AudioChannel->setPosition(pst, FMOD_TIMEUNIT_MS);
	}

	void AudioPlayer::Play()
	{
		m_AudioChannel->setPaused(false);
		m_Paused = false;
	}

	void AudioPlayer::Pause()
	{
		m_AudioChannel->setPaused(true);
		m_Paused = true;
	}

	void AudioPlayer::Mute()
	{
		m_AudioChannel->setMute(true);
		m_Muted = true;
	}

	void AudioPlayer::UnMute()
	{
		m_AudioChannel->setMute(false);
		m_Muted = false;
	}

	void AudioPlayer::SetVolume(float32 volume)
	{
		m_AudioChannel->setVolume(volume);
	}

	void AudioPlayer::Open(string path)
	{
		AVFormatContext* fmtCtx = nullptr;
		avformat_open_input(&fmtCtx, path.c_str(), nullptr, nullptr);
		avformat_find_stream_info(fmtCtx, nullptr);

		// Setup the decoder.
		const AVCodec* avCodec = nullptr;

		// Find the audio stream.
		int32 audioStreamIndex = -1;
		AVCodecParameters* codecParams = nullptr;

		for (int32 i = 0; i < fmtCtx->nb_streams; i++)
		{
			// Fetch next stream.
			AVStream* stream = fmtCtx->streams[i];

			// Search for video stream.
			codecParams = stream->codecpar;
			avCodec = avcodec_find_decoder(codecParams->codec_id);

			// No decoder found.
			if (!avCodec) continue;

			if (codecParams->codec_type == AVMediaType::AVMEDIA_TYPE_AUDIO)
			{
				audioStreamIndex = i;
				break;
			}
		}

		if (audioStreamIndex == -1)
		{
			ERROR("No audio stream found.");
		}

		AVCodecContext* avCodecContext = avcodec_alloc_context3(avCodec);
		if (!avCodecContext)
		{
			avcodec_free_context(&avCodecContext);
			ERROR("Failed to allocate AVCodecContext for audio stream.");
			return;
		}

		if (avcodec_parameters_to_context(avCodecContext, codecParams) < 0)
		{
			avcodec_free_context(&avCodecContext);
			ERROR("Failed to extract parameters from context.");
			return;
		}

		if (avcodec_open2(avCodecContext, avCodec, NULL) < 0)
		{
			avcodec_free_context(&avCodecContext);
			ERROR("Could not open codec\n");
			return;
		}


		// Prepare the resampler for encoding to wav.
		SwrContext* avResampler = swr_alloc();
		if (!avResampler)
		{
			avcodec_free_context(&avCodecContext);
			ERROR("Failed to allocate the resampler context.\n");
			return;
		}

		// Set resampling parameters.
		av_opt_set_int(avResampler, "in_channel_layout", avCodecContext->ch_layout.u.mask, 0); // In this case ch_layout.u.mask is the channel_layout value for AV_CH_LAYOUT_STEREO
		av_opt_set_int(avResampler, "in_sample_rate", avCodecContext->sample_rate, 0);
		av_opt_set_sample_fmt(avResampler, "in_sample_fmt", avCodecContext->sample_fmt, 0);

		av_opt_set_int(avResampler, "out_channel_layout", AV_CH_LAYOUT_STEREO, 0);	// Always format to stereo.
		av_opt_set_int(avResampler, "out_sample_rate", avCodecContext->sample_rate, 0);
		av_opt_set_sample_fmt(avResampler, "out_sample_fmt", AV_SAMPLE_FMT_S16, 0); // Resample to signed 16-bit values.

		// Initialize the resampler.
		int32 errorCode = swr_init(avResampler);
		if (errorCode < 0)
		{
			avcodec_free_context(&avCodecContext);
			swr_free(&avResampler);
			ERROR("Failed to initialize the resampler (%d)\n", errorCode);
			return;
		}

		AVFrame* avFrame = av_frame_alloc();
		AVPacket* avPacket = av_packet_alloc();

		// Extract the samples from the file.
		std::vector<int16> samples;

		while (!av_read_frame(fmtCtx, avPacket))
		{
			// Check if it is the packet from our stream. 
			if (avPacket->stream_index != audioStreamIndex)
			{
				// Dereference the packet to prevent memory leaks. 
				av_packet_unref(avPacket);
				continue;
			}

			int response = avcodec_send_packet(avCodecContext, avPacket);
			if (response < 0)
			{
				char msg[64]; av_make_error_string(msg, sizeof(msg), response);
				av_packet_unref(avPacket);
				av_packet_free(&avPacket);
				avcodec_free_context(&avCodecContext);
				ERROR("Could not decode packet.\n%s", msg);
				return;
			}

			// Fetch frames and decode/encode to wave.
			while (1)
			{
				// Fetch next frame.
				response = avcodec_receive_frame(avCodecContext, avFrame);
				// Check if we should break (end of file).
				if (response == AVERROR(EAGAIN) || response == AVERROR_EOF)
				{
					av_frame_unref(avFrame);
					break;
				}
				// Error which is not end of file.
				if (response < 0)
				{
					av_packet_unref(avPacket);
					av_packet_free(&avPacket);
					av_frame_unref(avFrame);
					av_frame_free(&avFrame);
					avcodec_free_context(&avCodecContext);
					ERROR("Failed to receive frame from packet\n");
					return;
				}

				// Resample the audio frame to the desired format
				int maxDstSamples = av_rescale_rnd(avFrame->nb_samples, avCodecContext->sample_rate, avCodecContext->sample_rate, AV_ROUND_UP);
				int dstBufSize = av_samples_get_buffer_size(NULL, avCodecContext->ch_layout.nb_channels, maxDstSamples, AV_SAMPLE_FMT_S16, 0);

				uint8_t* dstBuffer = new uint8_t[dstBufSize];
				int numDstSamples = swr_convert(avResampler, &dstBuffer, maxDstSamples, (const uint8_t**)avFrame->data, avFrame->nb_samples);

				if (numDstSamples < 0) {

					av_freep(&dstBuffer);

					av_packet_unref(avPacket);
					av_packet_free(&avPacket);

					av_frame_unref(avFrame);
					av_frame_free(&avFrame);

					avcodec_free_context(&avCodecContext);
					swr_free(&avResampler);

					ERROR("Error while resampling audio frame.\n");
					return;
				}

				// Store the resampled audio data in memory (WAV format)
				samples.insert(samples.end(), (short*)dstBuffer, (short*)dstBuffer + dstBufSize / 2);

				delete[] dstBuffer;
				av_frame_unref(avFrame);
			}

			av_frame_unref(avFrame);
			av_packet_unref(avPacket);
		}

		// Free any allocated memory.
		av_frame_unref(avFrame);
		av_packet_unref(avPacket);
		av_frame_free(&avFrame);
		av_packet_free(&avPacket);
		avcodec_free_context(&avCodecContext);

		// Store audio data.
		m_AudioData.nbChannels = codecParams->ch_layout.nb_channels;
		m_AudioData.sampleRate = codecParams->sample_rate;

		m_AudioData.samples.resize(samples.size());
		memcpy(m_AudioData.samples.data(), samples.data(), samples.size() * sizeof(int16));
	}

	void AudioPlayer::Close()
	{
		m_Sound->release();
	}

	void AudioPlayer::CreateSoundAndAudioChannel(FMOD::System& fmodSystem)
	{
		// Create audio source from audio data.
		FMOD_CREATESOUNDEXINFO exinfo = { };
		exinfo.cbsize = sizeof(FMOD_CREATESOUNDEXINFO);
		exinfo.numchannels = m_AudioData.nbChannels;
		exinfo.format = FMOD_SOUND_FORMAT_PCM16;
		exinfo.defaultfrequency = m_AudioData.sampleRate;
		exinfo.length = m_AudioData.samples.size() * sizeof(uint16);

		// Construct the fmod sound and store as unique_ptr.
		FMOD::Sound* pSound;
		fmodSystem.createSound(
			(const char*)m_AudioData.samples.data(),
			FMOD_OPENMEMORY | FMOD_OPENRAW, &exinfo,
			&pSound);
		m_Sound = std::unique_ptr<FMOD::Sound>(pSound);
		
		// Construct the fmod audio channel and store as unique_ptr.
		FMOD::Channel* pAudioChannel;
		fmodSystem.playSound(m_Sound.get(), nullptr, false, &pAudioChannel);
		m_AudioChannel = std::unique_ptr<FMOD::Channel>(pAudioChannel);

		// Set initially paused.
		m_AudioChannel->setPaused(true);
	}

}; // End of namespace app.