#pragma once
#include "types.h"

namespace app
{

	struct MediaMetaData
	{

	};

	class MediaPlayer
	{

	public:

		/*
		* Tries to construct a media player from the media file at
		* the given path. Whenever the file contains both an audio
		* and a video stream, a video player is constructed. If the
		* file only contains an audio stream, an audio player is
		* constructed.
		* @param[in] path				Path to the media file.
		* @returns						Nullptr on faillure.
		*/
		static std::unique_ptr<MediaPlayer> Create(string path);

		MediaPlayer();
		virtual ~MediaPlayer() = default;

		/*
		* Update the mediaplayer.
		* @param[in] pts				Current presentation time in milliseconds.
		*/
		virtual void Update(int64 pts);

		/*
		* Seek in the media file.
		* @param[in] pts				Presentation time of the desired frame in milliseconds.
		*/
		virtual bool Seek(int64 pts);

		/*
		* Resume playing.
		*/
		virtual void Play();
		/*
		* Pause playing.
		*/
		virtual void Pause();

		/*
		* Mute the audio track.
		*/
		virtual void Mute();
		/*
		* Unmute the audio track.
		*/
		virtual void UnMute();
		/*
		* Set the audio level for the media.
		* @param[in] volume			Media player specific volume.
		* @param[in] master			Master volume.
		*/
		virtual void SetVolume(float32 volume, float32 master = 1.0f);

		/*
		* Retrieve whether the media player is in paused state.
		*/
		bool paused() const;
		/*
		* Retrieve whether the media player is in muted state.
		*/
		bool muted() const;
		/*
		* Retrieve the media player's current volume level.
		*/
		float32 volume() const;

		/*
		* Media duration in milliseconds.
		*/
		int64 duration() const;
		/*
		* Media offset in ms.
		*/
		int64 playbackOffset() const;
		/*
		* Path to the media file.
		*/
		string mediaPath() const;

		/*
		* Retrieve the unique id used for identifying the media player.
		*/
		uint32 id() const;

		/*
		* Set the playback offset for the media.
		* @param[in] offset			Playback offset.
		* @param[in] seek			Indicates whether the media player should immediately seek 
		*							to the correct playback position.
		*/
		virtual void SetPlaybackOffset(int64 offset, bool seek = true);

	protected:

		/*
		* Indicates if Open(..) was previously called.
		*/
		bool m_Initialized = false;

		/*
		* Indicates whether the media player is currently paused.
		*/
		bool m_Paused = false;
		/*
		* Indicates whether the media is currently muted.
		*/
		bool m_Muted = false;
		/*
		* Indicates the media's volume level.
		*/
		float32 m_Volume = 1.0f;
		/*
		* Application master volume.
		*/
		float32 m_MasterVolume = 1.0f;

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
		* Optional, path to the media that was loaded.
		*/
		string m_MediaPath = "";

		/*
		* Presentation time in the previous update.
		*/
		int64 m_PrevPresentationTime = 0;


	private:

		/*
		* Unique media player id.
		*/
		const uint32 m_UniquePlayerID;
		/*
		* Used to assign unique id's to the media player when created.
		*/
		static uint32 s_NextMediaPlayerID;


	};

}; // End of namespace app.