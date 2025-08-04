#pragma once
#include "types.h"

namespace app
{

	class MediaPlayer
	{
		
	public:

		MediaPlayer() = default;
		~MediaPlayer() = default;		

		/*
		* Update the mediaplayer.
		* @param[in] pst				Current presentation time in milliseconds.
		*/
		virtual void Update(uint64 pst) = 0;

		/*
		* Seek in the media file.
		* @param[in] pst				Presentation time of the desired frame in milliseconds.
		*/
		virtual void Seek(uint64 pst) = 0;

		/*
		* Set the media to playing.
		*/
		virtual void Play() = 0;
		/*
		* Set the media player paused. 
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
		bool GetPaused();
		/*
		* Retrieve whether the media player is in muted state.
		*/
		bool GetMuted();
		/*
		* Retrieve the media player's current volume level.
		*/
		float32 GetVolume();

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
		* Implements the logic for loading a media file from disk.
		*/
		virtual void Open(string path) = 0;
		/*
		* Frees any of the previously allocated media resources.
		*/
		virtual void Close() = 0;

	};

}; // End of namespace app.