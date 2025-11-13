#pragma once
#include "MediaPlayer.h"
#include "AudioData.h"
#include "OpenComm.h"
#include <miniaudio/miniaudio.h>

namespace app
{

	class AudioPlayer : public MediaPlayer
	{
	public:

		friend class OpenComm;

		virtual ~AudioPlayer() override;

		/*
		* Creates an AudioPlayer from the media file from the given path.
		* @param[in] path			Path to the media file.
		* @returns					Pointer to the created AudioPlayer. Nullptr on faillure.
		*/
		static std::unique_ptr<AudioPlayer> Create(string path);
		/*
		* Constructs an AudioPlayer from the given audio data.
		*/
		static std::unique_ptr<AudioPlayer> Create(AudioData& audioData);
		/*
		* Extracts audio as WAV from media file.
		* @param[in] path				Path to the media file.
		* @param[out] audioData			Audio data decoded from file. Only on success.
		* @returns						True if audio data was successfully decoded.
		*/
		static bool DecodeAudio(string path, AudioData& audioData);

		/*
		* Update the mediaplayer.
		* @param[in] pts				Current presentation time in milliseconds.
		*/
		virtual void Update(int64 pts) override;

		/*
		* Seek in the media file.
		* @param[in] pts				Presentation time of the desired frame in milliseconds.
		*/
		virtual bool Seek(int64 pts) override;

		/*
		* Set the media to playing.
		*/
		virtual void Play() override;
		/*
		* Set the media player paused.
		*/
		virtual void Pause() override;

		/*
		* Mute the media player.
		*/
		virtual void Mute() override;
		/*
		* Unmute the media player.
		*/
		virtual void UnMute() override;
		/*
		* Set the audio level for the media.
		*/
		virtual void SetVolume(float32 volume, float32 master = 1.0f) override;

		/*
		* Sets the playback offset for the audio player. Updates the
		* state accordingly.
		*/
		virtual void SetPlaybackOffset(int64 offset, bool seek) override;

		/*
		* Retrieve the audio data corresponding to the player.
		*/
		const AudioData& GetAudioData()const;

	protected:

		/*
		* Opens the media player for the media at the given path.
		* @param[in] path				Path to the media file.
		* @param[in] fmodSystem			System used for playback of sound.
		*/
		AudioPlayer(AudioData audioData);

		/*
		* Stores the data for playing back audio.
		*/
		AudioData m_AudioData;


		/*
		* Frees any of the previously allocated media resources.
		*/
		void Close();

		/*
		* Creates the fmod sound and channel objects
		* for playback of the audio.
		*/
		void CreateSoundAndAudioChannel();

	private:

		static bool s_RecreateOutputAudio;

		/*
		* Sound object user for audio playback.
		*/
		ma_sound m_Sound{};
		/*
		* Buffer containing data for sound.
		*/
		ma_audio_buffer m_AudioBuffer{};

		/*
		* Indicates whether the audio is currently playing.
		*/
		bool m_AudioPlaying = false;

		/*
		* Seeks only in the audio.
		*/
		bool AudioSeek(int64 pts);

	}; // End of class AudioPlayer.

}; // End of namespace app.


