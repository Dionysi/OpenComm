#include "AudioPlayer.h"
#include "core/debug/Log.h"

#include <vector>
#include <algorithm>

extern "C"
{
#include <libavformat/avformat.h>		// avformat_open_input, av_read_frame
#include <libavcodec/avcodec.h>			// avcodec_send_packet, avcodec_receive_frame
#include <libswresample/swresample.h>	// swr_alloc_set_opts, swr_convert
#include <libavutil/opt.h>				// av_opt_set
}


namespace app
{

	bool AudioPlayer::s_RecreateOutput = false;

	// Initialization functions.

	std::unique_ptr<AudioPlayer> AudioPlayer::Create(string path)
	{
		// Try decoding the audio.
		AudioData audioData{ };
		if (DecodeAudio(path, audioData))
		{
			return std::unique_ptr<AudioPlayer>(new AudioPlayer(audioData));
		}

		return nullptr;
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

	AudioPlayer::~AudioPlayer()
	{
		Close();
	}


	// Media playback functions.

	void AudioPlayer::Update(int64 pts)
	{
		// Check if the audio should wait to be played.
		if (pts < 0 && AudioPlaying())
		{
			ma_sound_stop(&m_Sound);
			m_AudioPlaying = false;
		}
		else if (pts >= 0 && !m_Paused && !AudioPlaying())
		{
			Seek(pts);
			ma_sound_start(&m_Sound);
			m_AudioPlaying = true;
		}

		// Rebuild output whenever necessary.
		if (s_RecreateOutput)
		{
			bool paused = m_Paused;

			Pause();
			Close();
			RecreateOutput();

			paused ? Pause() : Play();
		}

		// Set last update pts.
		m_LastUpdatePts = pts;
	}

	bool AudioPlayer::Seek(int64 pts)
	{

		// Set position.
		int64 pcm = std::clamp((pts * m_AudioData.sampleRate) / 1000ll, 0ll, (int64)m_AudioData.samples.size());
		ma_result result = ma_sound_seek_to_pcm_frame(&m_Sound, pcm);

		if (result != MA_SUCCESS) return false;
		m_LastUpdatePts = pts;

		if (pts < 0)
		{
			m_AudioPlaying = false;
			ma_sound_stop(&m_Sound);
		}

		return true;
	}

	void AudioPlayer::Play()
	{
		Seek(m_LastUpdatePts);
		ma_sound_start(&m_Sound);
		m_Paused = false;
		m_AudioPlaying = true;
	}

	void AudioPlayer::Pause()
	{
		ma_sound_stop(&m_Sound);
		m_Paused = true;
		m_AudioPlaying = false;
	}

	void AudioPlayer::Mute()
	{
		ma_sound_set_volume(&m_Sound, 0.0f);
		m_Muted = true;
	}

	void AudioPlayer::UnMute()
	{
		SetVolume(m_Volume);
		m_Muted = false;
	}

	void AudioPlayer::SetVolume(float32 volume)
	{
		if (!m_Muted)
		{
			ma_sound_set_volume(&m_Sound, volume);
		}
		m_Volume = volume;
	}


	// Utilities.

	bool AudioPlayer::GetMuted() const
	{
		return m_Muted;
	}

	float32 AudioPlayer::GetVolume() const
	{
		return m_Volume;
	}

	const AudioData& AudioPlayer::GetAudioData() const
	{
		return m_AudioData;
	}

	int64 AudioPlayer::GetAudioDuration() const
	{
		return m_AudioDuration;
	}


	// Private functions.

	// Initialization.

	AudioPlayer::AudioPlayer(AudioData audioData)
		: m_AudioData(audioData)
	{
		RecreateOutput();

		// Compute audio duration.
		m_AudioDuration =											// SampleRate is in samples per second so
			(m_AudioData.samples.size() * 1000) /					// we scale to samples per millisecond by
			(m_AudioData.nbChannels * m_AudioData.sampleRate);		// multiplying with 1000.

		// Set media playback initially to GetPaused.
		Pause();
	}


	void AudioPlayer::Close()
	{
		ma_sound_uninit(&m_Sound);
		ma_audio_buffer_uninit(&m_AudioBuffer);
	}

	void AudioPlayer::RecreateOutput()
	{
		ma_engine& audioEngine = OpenComm::AudioEngine();

		// Compute frame count: samples are interleaved.
		uint64 totalSamples = m_AudioData.samples.size();
		if (m_AudioData.nbChannels == 0 || m_AudioData.sampleRate == 0 || totalSamples == 0)
		{
			return;
		}
		uint64 frameCount = totalSamples / m_AudioData.nbChannels;

		// Configure an in-memory audio buffer as data source.
		ma_audio_buffer_config bufferConfig =
			ma_audio_buffer_config_init(
				ma_format_s16,
				static_cast<ma_uint32>(m_AudioData.nbChannels),
				static_cast<ma_uint64>(frameCount),
				m_AudioData.samples.data(),
				nullptr
			);
		bufferConfig.sampleRate = m_AudioData.sampleRate;

		ma_result result = ma_audio_buffer_init(&bufferConfig, &m_AudioBuffer);
		ASSERT_RELEASE(result == MA_SUCCESS);

		// Wrap the buffer in a ma_sound so it can be controlled independently.
		result = ma_sound_init_from_data_source(
			&audioEngine,
			&m_AudioBuffer,
			0,                 // flags (0 = normal, non-spatial)
			nullptr,           // pGroup
			&m_Sound
		);
		ASSERT_RELEASE(result == MA_SUCCESS);

		ma_sound_stop(&m_Sound);
		ma_sound_set_looping(&m_Sound, MA_FALSE);

		SetVolume(m_Volume);
	}


	// Utilities.

	inline bool AudioPlayer::AudioPlaying()
	{
		return m_AudioPlaying;
		
		// // Ideally this would be handled with the
		// // ma_sound_is_playing() and ma_sound_at_end() 
		// // functions, but for some reason this was not 
		// // working properly.
		//return ma_sound_is_playing(&m_Sound) && !ma_sound_at_end(&m_Sound);
	}

}; // End of namespace app.