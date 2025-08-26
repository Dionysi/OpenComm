#pragma once
#include "types.h"

namespace app
{

	struct MediaMetaData
	{
		/*
		* Media duration in ms. 
		*/
		uint64 duration = 0;
		/*
		* Optional intended playback offset. 
		* Used for synchronizing playback between
		* different media players.
		* The offset determines the start in ms
		* for the media. For example: playback-
		* Offset = 1500 indicates that the media
		* should start playing at 1500 seconds.
		*/
		uint64 playbackOffset = 0;

		/*
		* Optional, path to the media that was loaded.
		*/
		string path = "";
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
		~MediaPlayer() = default;		

		/*
		* Update the mediaplayer.
		* @param[in] pts				Current presentation time in milliseconds.
		*/
		virtual void Update(uint64 pts) = 0;

		/*
		* Seek in the media file.
		* @param[in] pts				Presentation time of the desired frame in milliseconds.
		*/
		virtual bool Seek(uint64 pts) = 0;

		/*
		* Resume playing.
		*/
		virtual void Play() = 0;
		/*
		* Pause playing. 
		*/
		virtual void Pause() = 0;

		/*
		* Mute the audio track.
		*/
		virtual void Mute() = 0;
		/*
		* Unmute the audio track.
		*/
		virtual void UnMute() = 0;
		/*
		* Set the audio level for the media.
		*/
		virtual void SetVolume(float32 volume) = 0;

		/*
		* Retrieve whether the media player is in paused state.
		*/
		const bool GetPaused();
		/*
		* Retrieve whether the media player is in muted state.
		*/
		const bool GetMuted();
		/*
		* Retrieve the media player's current volume level.
		*/
		const float32 GetVolume();

		/*
		* Retrieve the media meta data.
		*/
		const MediaMetaData GetMetaData();

		/*
		* Retrieve the unique id used for identifying the media player.
		*/
		const uint32 GetID();

		/*
		* Set the playback offset for the media.
		* @param[in] offset			Playback offset.
		*/
		void SetPlaybackOffset(uint64 offset);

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

		MediaMetaData m_MetaData;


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