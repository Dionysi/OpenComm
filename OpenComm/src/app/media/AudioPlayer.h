#pragma once
#include "types.h"
#include "OpenComm.h"
#include "AudioData.h"
#include <miniaudio/miniaudio.h>

namespace app
{

	class AudioPlayer
	{

	public:

		friend class OpenComm;

		/*
		* Creates an AudioPlayer from the media file from the given path.
		* @param[in] path			Path to the media file.
		* @returns					Pointer to the created AudioPlayer. Nullptr on faillure.
		*/
		static std::unique_ptr<AudioPlayer> Create(string path);
		/*
		* Extracts raw pcm data from media file.
		* @param[in] path				PAth to the media file.
		* @param[out] audioData			Audio data containing decoded samples.
		* @returns						Fals whenever the:
		*								- audio file could not be found;
		*								- audio codex is not supported.
		*/
		static bool DecodeAudio(string path, AudioData& audioData);

		/*
		* Release any previously allocated resources.
		*/
		~AudioPlayer();
		
		/*
		* Updates the audio decoder.
		*/
		void Update(int64 pts);
		/*
		* Seek in the media file.
		* @param[in] pts				Presentation time of the desired frame in milliseconds.
		*/
		bool Seek(int64 pts);

		/*
		* Set the media to playing.
		*/
		void Play();
		/*
		* Set the media player GetPaused.
		*/
		void Pause();

		/*
		* Mute the media player.
		*/
		void Mute();
		/*
		* Unmute the media player.
		*/
		void UnMute();
		/*
		* Set the audio level for the media.
		*/
		void SetVolume(float32 volume);

		/*
		* Retrieve if the audio player is currently muted.
		*/
		bool GetMuted() const;
		/*
		* Retrieve the current volume level.
		*/
		float32 GetVolume() const;
		/*
		* Retrieve the audio data corresponding to the player.
		*/
		const AudioData& GetAudioData()const;
		/*
		* Retrieve the duration of the audio in ms.
		*/
		int64 GetAudioDuration() const;

	private:

		/*
		* Indicates that each object should recreate it's sound object
		* because the playback device was recreated.
		*/
		static bool s_RecreateOutput;

		/*
		* Stores the data for playing back audio.
		*/
		AudioData m_AudioData;

		/*
		* Sound object user for audio playback.
		*/
		ma_sound m_Sound{};
		/*
		* Buffer containing data for sound.
		*/
		ma_audio_buffer m_AudioBuffer{};

		/*
		* Indicates if the audio is playing, regardless
		* of not being paused. This is required for 
		* correctly handling starting playing later due
		* to the playback offsets.
		*/
		bool m_AudioPlaying = false;
		/*
		* Indicates if playback should currently be GetPaused.
		*/
		bool m_Paused = false;
		/*
		* Indicates if the GetVolume was GetMuted by the user.
		*/
		bool m_Muted = false;

		/*
		* Volume set for the player at last SetVolume() call.
		*/
		float32 m_Volume = 1.0f;
		/*
		* Presentation time at last update call.
		*/
		int64 m_LastUpdatePts = 0;
		/*
		* Duration of the audio in ms.
		*/
		int64 m_AudioDuration = 0;

		/*
		* Initialize the AudioPlayer object from a valid AudioData struct.
		* This function can only be called from the Create() function.
		*/
		AudioPlayer(AudioData audioData);

		/*
		* Frees any of the previously allocated media resources.
		*/
		void Close();
		/*
		* Creates the ma sound and buffer.
		*/
		void RecreateOutput();

		/*
		* Retrieve if the ma_sound is currently playing.
		*/
		inline bool AudioPlaying();


	}; // End of class AudioPlayer.

}; // End of namespace app.