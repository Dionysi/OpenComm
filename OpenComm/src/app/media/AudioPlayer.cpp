#include "AudioPlayer.h"
#include "OpenComm.h"

extern "C"
{
#include <libavformat/avformat.h>		// avformat_open_input, av_read_frame
#include <libavcodec/avcodec.h>			// avcodec_send_packet, avcodec_receive_frame
#include <libswresample/swresample.h>	// swr_alloc_set_opts, swr_convert
#include <libavutil/opt.h>				// av_opt_set
}

#include "core/debug/Log.h"

#include "core/error/FatalError.h"
#include <vector>
#include <algorithm>


namespace app
{
	// Indicates that each audio player should rebuild its output channels.
	bool AudioPlayer::s_RecreateOutputAudio = false;


	std::unique_ptr<AudioPlayer> AudioPlayer::Create(string path)
	{
		// Try decoding the audio.
		AudioData audioData{ 0, 0, std::vector<int16>() };
		if (!DecodeAudio(path, audioData))
		{
			return nullptr;
		}

		return Create(audioData);
	}

	std::unique_ptr<AudioPlayer> AudioPlayer::Create(AudioData& audioData)
	{
		return std::unique_ptr<AudioPlayer>(new AudioPlayer(audioData));
	}

	bool AudioPlayer::DecodeAudio(string path, AudioData& audioData)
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
			core::Debug::Log("[AudioPlayer::DecodeAudio] No audio stream found.");
			return false;
		}

		AVCodecContext* avCodecContext = avcodec_alloc_context3(avCodec);
		if (!avCodecContext)
		{
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&fmtCtx);
			core::Debug::Log("[AudioPlayer::DecodeAudio] Failed to allocate AVCodecContext for audio stream.");
			return false;
		}

		if (avcodec_parameters_to_context(avCodecContext, codecParams) < 0)
		{
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&fmtCtx);
			core::Debug::Log("[AudioPlayer::DecodeAudio] Failed to extract parameters from context.");
			return false;
		}

		if (avcodec_open2(avCodecContext, avCodec, NULL) < 0)
		{
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&fmtCtx);
			core::Debug::Log("[AudioPlayer::DecodeAudio] Could not open codec\n");
			return false;
		}


		// Prepare the resampler for encoding to wav.
		SwrContext* avResampler = swr_alloc();
		if (!avResampler)
		{
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&fmtCtx);
			core::Debug::Log("[AudioPlayer::DecodeAudio] Failed to allocate the resampler context.\n");
			return false;
		}

		// No audio channels. 
		if (avCodecContext->ch_layout.nb_channels == 0)
		{
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&fmtCtx);
			return false;
		}

		// Create audio input channel layout.
		// Prefer the decoder provided layout if valid.
		AVChannelLayout inputLayout;

		if (avCodecContext->ch_layout.order != AV_CHANNEL_ORDER_UNSPEC ||
			avCodecContext->ch_layout.u.mask != 0 ||
			avCodecContext->ch_layout.nb_channels == 1) // Mono is valid.
		{
			if (av_channel_layout_copy(&inputLayout, &avCodecContext->ch_layout) != 0)
			{
				avcodec_free_context(&avCodecContext);
				avformat_close_input(&fmtCtx);
				return false;
			}
		}
		else
		{
			av_channel_layout_default(&inputLayout, avCodecContext->ch_layout.nb_channels);
		}

		// Create audio output channel layout.
		AVChannelLayout outputLayout;
		const int32 nbChannels = 2; // We always resample to stereo.
		av_channel_layout_default(&outputLayout, nbChannels);


		int32 errorCode = swr_alloc_set_opts2
		(
			&avResampler,
			&outputLayout, AV_SAMPLE_FMT_S16, avCodecContext->sample_rate,
			&inputLayout, avCodecContext->sample_fmt, avCodecContext->sample_rate,
			0, nullptr
		);

		if (errorCode < 0 || !avResampler)
		{
			av_channel_layout_uninit(&inputLayout);
			av_channel_layout_uninit(&outputLayout);
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&fmtCtx);
			core::Debug::Log("[AudioPlayer::DecodeAudio] Failed to initialize the resampler (%d)\n", errorCode);
			return false;
		}

		//// Set resampling parameters.
		//av_opt_set_int(avResampler, "in_channel_layout", avCodecContext->ch_layout.u.mask, 0); // In this case ch_layout.u.mask is the channel_layout value for AV_CH_LAYOUT_STEREO
		//av_opt_set_int(avResampler, "in_sample_rate", avCodecContext->sample_rate, 0);
		//av_opt_set_sample_fmt(avResampler, "in_sample_fmt", avCodecContext->sample_fmt, 0);

		//av_opt_set_int(avResampler, "out_channel_layout", AV_CH_LAYOUT_STEREO, 0);	// Always format to stereo.
		//av_opt_set_int(avResampler, "out_sample_rate", avCodecContext->sample_rate, 0);
		//av_opt_set_sample_fmt(avResampler, "out_sample_fmt", AV_SAMPLE_FMT_S16, 0); // Resample to signed 16-bit values.


		// Initialize the resampler.
		errorCode = swr_init(avResampler);
		if (errorCode < 0)
		{
			av_channel_layout_uninit(&inputLayout);
			av_channel_layout_uninit(&outputLayout);
			avcodec_free_context(&avCodecContext);
			avformat_close_input(&fmtCtx);
			swr_free(&avResampler);
			core::Debug::Log("[AudioPlayer::DecodeAudio] Failed to initialize the resampler (%d)\n", errorCode);
			return false;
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

			int32 response = avcodec_send_packet(avCodecContext, avPacket);
			if (response < 0)
			{
				int8 msg[64]; av_make_error_string((char*)msg, sizeof(msg), response);
				av_channel_layout_uninit(&inputLayout);
				av_channel_layout_uninit(&outputLayout);
				swr_free(&avResampler);
				av_frame_unref(avFrame);
				av_packet_unref(avPacket);
				av_frame_free(&avFrame);
				av_packet_free(&avPacket);
				avcodec_free_context(&avCodecContext);
				core::Debug::Log("[AudioPlayer::DecodeAudio] Could not decode packet.\n%s", msg);
				return false;
			}

			// Fetch frames and decode/encode to wave.
			while (1)
			{
				// Fetch next frame.
				response = avcodec_receive_frame(avCodecContext, avFrame);
				// Check if we should break (end of file).
				if (response == AVERROR(EAGAIN) || response == AVERROR_EOF)
				{
					break;
				}

				// Error which is not end of file.
				if (response < 0)
				{
					av_channel_layout_uninit(&inputLayout);
					av_channel_layout_uninit(&outputLayout);
					swr_free(&avResampler);
					av_frame_unref(avFrame);
					av_packet_unref(avPacket);
					av_frame_free(&avFrame);
					av_packet_free(&avPacket);
					avcodec_free_context(&avCodecContext);
					core::Debug::Log("[AudioPlayer::DecodeAudio] Failed to receive frame from packet\n");
					return false;
				}

				int32 maxDstSamples = av_rescale_rnd(avFrame->nb_samples,
					avCodecContext->sample_rate,
					avCodecContext->sample_rate,
					AV_ROUND_UP);

				uint8* dstData[AV_NUM_DATA_POINTERS] = { nullptr };

				int32 ret = av_samples_alloc(dstData, NULL, nbChannels, maxDstSamples, AV_SAMPLE_FMT_S16, 0);
				if (ret < 0)
				{
					av_channel_layout_uninit(&inputLayout);
					av_channel_layout_uninit(&outputLayout);
					swr_free(&avResampler);
					av_frame_unref(avFrame);
					av_packet_unref(avPacket);
					av_frame_free(&avFrame);
					av_packet_free(&avPacket);
					avcodec_free_context(&avCodecContext);
					av_freep(&dstData[0]);
					core::Debug::Log("[AudioPlayer::DecodeAudio] av_samples_alloc failed");
					return false;
				}

				// Now do the resampling
				int32 numDstSamples = swr_convert(avResampler, dstData, maxDstSamples, (const uint8**)avFrame->data, avFrame->nb_samples);

				if (numDstSamples < 0)
				{
					int8 msg[64]; av_make_error_string((char*)msg, sizeof(msg), numDstSamples);
					av_channel_layout_uninit(&inputLayout);
					av_channel_layout_uninit(&outputLayout);
					swr_free(&avResampler);
					av_frame_unref(avFrame);
					av_packet_unref(avPacket);
					av_frame_free(&avFrame);
					av_packet_free(&avPacket);
					avcodec_free_context(&avCodecContext);
					av_freep(&dstData[0]);
					core::Debug::Log("[AudioPlayer::DecodeAudio] swr_convert failed\n%s", msg);
					return false;
				}

				// Calculate the actual size in bytes of the resampled audio
				int32 bufferSize = av_samples_get_buffer_size(NULL, nbChannels, numDstSamples, AV_SAMPLE_FMT_S16, 0);

				// Use the buffer safely (e.g., store in your output vector)
				samples.insert(samples.end(), (int16*)dstData[0], (int16*)(dstData[0]) + bufferSize / 2);

				// Free correctly — ONLY the first pointer!
				av_freep(&dstData[0]);

			}

			av_frame_unref(avFrame);
			av_packet_unref(avPacket);
		}

		// Store audio data.
		audioData.nbChannels = nbChannels;
		audioData.sampleRate = avCodecContext->sample_rate;
		audioData.samples.resize(samples.size());
		memcpy(audioData.samples.data(), samples.data(), samples.size() * sizeof(int16));

		// Free any allocated memory.
		av_channel_layout_uninit(&inputLayout);
		av_channel_layout_uninit(&outputLayout);
		swr_free(&avResampler);
		av_frame_unref(avFrame);
		av_packet_unref(avPacket);
		av_frame_free(&avFrame);
		av_packet_free(&avPacket);
		avcodec_free_context(&avCodecContext);

		return true;
	}


	AudioPlayer::AudioPlayer(AudioData audioData)
		: m_AudioData(audioData)
	{
		CreateSoundAndAudioChannel();

		// Compute the audio duration.
		int64 audioDuration =										// SampleRate is in samples per second so
			(m_AudioData.samples.size() * 1000) /					// we scale to samples per millisecond by
			(m_AudioData.nbChannels * m_AudioData.sampleRate);		// multiplying with 1000.

		m_Duration = audioDuration;
		m_PlaybackOffset = 0;

		// Set paused initially to true.
		Pause();

	}


	void AudioPlayer::Update(int64 pts)
	{
		// Check if the audio should wait to be played.
		if ((pts + m_PlaybackOffset) < 0 && m_AudioPlaying)
		{
			m_AudioChannel->setPaused(true);
			m_AudioPlaying = false;
		}
		else if ((pts + m_PlaybackOffset) >= 0 && !m_Paused && !m_AudioPlaying)
		{
			//AudioSeek(pts);
			m_AudioChannel->setPaused(false);
			m_AudioPlaying = true;
		}

		// Rebuild output whenever necessary.
		if (s_RecreateOutputAudio)
		{
			bool paused = m_Paused;

			Pause();
			Close();
			CreateSoundAndAudioChannel();

			paused ? Pause() : Play();
		}


		MediaPlayer::Update(pts);
	}

	bool AudioPlayer::Seek(int64 pts)
	{
		return MediaPlayer::Seek(pts) && AudioSeek(pts);

	}

	void AudioPlayer::Play()
	{
		MediaPlayer::Play();
		AudioSeek(m_PrevPresentationTime);
		if (m_AudioPlaying) m_AudioChannel->setPaused(false);
	}

	void AudioPlayer::Pause()
	{
		MediaPlayer::Pause();
		m_AudioChannel->setPaused(true);
		m_AudioPlaying = false;
	}

	void AudioPlayer::Mute()
	{
		MediaPlayer::Mute();
		m_AudioChannel->setMute(true);
	}

	void AudioPlayer::UnMute()
	{
		MediaPlayer::UnMute();
		m_AudioChannel->setMute(false);
	}

	void AudioPlayer::SetVolume(float32 volume, float32 master)
	{
		MediaPlayer::SetVolume(volume, master);

		m_AudioChannel->setVolume(volume * master);
	}

	void AudioPlayer::SetPlaybackOffset(int64 offset, bool seek)
	{
		MediaPlayer::SetPlaybackOffset(offset, seek);

		if (seek)
		{
			Seek(m_PrevPresentationTime);
		}
	}

	const AudioData& AudioPlayer::GetAudioData() const
	{
		return m_AudioData;
	}


	void AudioPlayer::Close()
	{
		m_Sound->release();
		m_Sound.release();

		m_AudioChannel.release();
	}

	void AudioPlayer::CreateSoundAndAudioChannel()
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
		OpenComm::FMOD()->createSound(
			(const char*)m_AudioData.samples.data(),
			FMOD_OPENMEMORY | FMOD_OPENRAW, &exinfo,
			&pSound);
		m_Sound = std::unique_ptr<FMOD::Sound>(pSound);

		// Construct the fmod audio channel and store as unique_ptr.
		FMOD::Channel* pAudioChannel;
		OpenComm::FMOD()->playSound(m_Sound.get(), nullptr, false, &pAudioChannel);
		m_AudioChannel = std::unique_ptr<FMOD::Channel>(pAudioChannel);

		// Set initially paused.
		m_AudioChannel->setPaused(true);
		m_AudioChannel->setMute(m_Muted);

		SetVolume(m_Volume, m_MasterVolume);
	}

	bool AudioPlayer::AudioSeek(int64 pts)
	{
		// Update pts according to playback offset.
		int64 presentationTime = pts + m_PlaybackOffset;
		FMOD_RESULT result;

		// Set position for audio.
		result = m_AudioChannel->setPosition(std::clamp(presentationTime, 0ll, m_Duration - 1), FMOD_TIMEUNIT_MS);

		// Whenever the audio finishes playing, the sound channel is deleted.
		// In this case, reconstruct.
		if (result != FMOD_OK)
		{
			Close();
			CreateSoundAndAudioChannel();

			m_AudioChannel->setPaused(m_Paused);
			m_AudioPlaying = !m_Paused;


			// Set position for audio.
			result = m_AudioChannel->setPosition(std::clamp(presentationTime, 0ll, m_Duration - 1), FMOD_TIMEUNIT_MS);
		}

		if (presentationTime < 0)
		{
			m_AudioPlaying = false;
			m_AudioChannel->setPaused(true);
		}

		return result == FMOD_RESULT::FMOD_OK;
	}

}; // End of namespace app.