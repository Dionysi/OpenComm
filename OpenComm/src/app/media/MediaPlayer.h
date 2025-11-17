#pragma once
#include "types.h"
#include "AudioPlayer.h"
#include "VideoDecoder.h"

namespace app
{

	class MediaPlayer
	{

	public:

		/*
		* Tries to construct a media player from the media file at
		* the given path.
		* @param[in] path				Path to the media file.
		* @returns						Nullptr on faillure when the media file
		*								does not contain any supported codec for
		*								audio of video data.
		*/
		static std::unique_ptr<MediaPlayer> Create(string path);

		/*
		* Update the mediaplayer.
		* @param[in] pts				Current presentation time in milliseconds.
		*/
		void Update(int64 pts);

		/*
		* Seek in the media file.
		* @param[in] pts				Presentation time of the desired frame in milliseconds.
		*/
		bool Seek(int64 pts);

		/*
		* Resume playing.
		*/
		void Play();
		/*
		* Pause playing.
		*/
		void Pause();

		/*
		* Mute the audio track.
		*/
		void Mute();
		/*
		* Unmute the audio track.
		*/
		void UnMute();
		/*
		* Set the audio level for the media.
		* @param[in] GetVolume			Media player specific GetVolume.
		* @param[in] master			Master GetVolume.
		*/
		void SetVolume(float32 volume);

		/*
		* Set the playback offset for the media.
		* @param[in] offset			Playback offset.
		* @param[in] seek			Indicates whether the media player should immediately seek
		*							to the correct playback position.
		*/
		void SetPlaybackOffset(int64 offset, bool seek = true);


		/*
		* Retrieve whether the media player is in GetPaused state.
		*/
		bool GetPaused() const;
		/*
		* Retrieve whether the media player is in GetMuted state.
		*/
		bool GetMuted() const;
		/*
		* Retrieve the media player's current GetVolume level.
		*/
		float32 GetVolume() const;

		/*
		* Media duration in milliseconds.
		*/
		int64 GetDuration() const;
		/*
		* Media offset in ms.
		*/
		int64 GetPlaybackOffset() const;
		/*
		* Path to the media file.
		*/
		string GetMediaPath() const;

		/*
		* Retrieve if the media has audio.
		*/
		bool HasAudio() const;
		/*
		* Retrieve if the media has video.
		*/
		bool HasVideo() const;

		/*
		* Retrieve the unique id used for identifying the media player.
		*/
		uint32 GetID() const;

		/*
		* Retrieve the AudioData from the AudioPlayer.
		* Whenever the MediaPlayer does not contain
		* any audio, a dummy object is returned. Check
		* using HasAudio() for valid audio data.
		*/
		const AudioData GetAudioData() const;
		/*
		* Retrieve the FrameDisplayData from the VideoDecoder.
		* If the MediaPlayer does not contain video data, a 
		* dummy object is returned. Check using HasVideo to 
		* see if valid frame display data is returned.
		*/
		const FrameDisplayData GetFrameDisplayData() const;

	private:

		std::unique_ptr<AudioPlayer> m_AudioPlayer = nullptr;
		std::unique_ptr<VideoDecoder> m_VideoDecoder = nullptr;

		/*
		* Indicates whether the media player is currently GetPaused.
		*/
		bool m_Paused = false;

		/*
		* Media duration in ms.
		*/
		int64 m_Duration = 0;
		/*
		* Used for synchronizing playback between
		* different media players.
		* The offset determines the start in ms
		* for the media. For example: playback-
		* Offset = 1500 indicates that the media
		* should start playing at 1500 seconds.
		*/
		int64 m_PlaybackOffset = 0;
		/*
		* Presentation timestamp at last update call.
		*/
		int64 m_LastUpdatePts = 0;

		/*
		* Optional, path to the media that was loaded.
		*/
		string m_MediaPath = "";


		/*
		* Unique media player id.
		*/
		const uint32 m_UniquePlayerID;
		/*
		* Used to assign unique id's to the media player when created.
		*/
		static uint32 s_NextMediaPlayerID;

		/*
		* Private constructor for initializing the MediaPlayer
		* with an audio player and/or a video decoder.
		*/
		MediaPlayer(string path, std::unique_ptr<AudioPlayer> audioPlayer, std::unique_ptr<VideoDecoder> videoDecoder);

	};

}; // End of namespace app.