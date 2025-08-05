#pragma once
#include "AudioPlayer.h"
#include "VideoData.h"
#include <fmod/fmod.hpp>

namespace app
{

	class VideoPlayer : public AudioPlayer
	{

	public:

		/*
		* Opens the media player for the media at the given path.
		* @param[in] path				Path to the media file.
		* @param[in] fmodSystem			System used for playback of sound.
		*/
		VideoPlayer(string path, FMOD::System& fmodSystem);

		/*
		* Update the mediaplayer.
		* @param[in] pst				Current presentation time in milliseconds.
		*/
		virtual void Update(uint64 pst) override;

		/*
		* Seek in the media file.
		* @param[in] pst				Presentation time of the desired frame in milliseconds.
		*/
		virtual void Seek(uint64 pst) override;

		/*
		* Set the media to playing.
		*/
		virtual void Play() override;
		/*
		* Set the media player paused.
		*/
		virtual void Pause() override;

	protected:

		/*
		* Maintains the data for video playback.
		*/
		VideoData m_VideoData;

		/*
		* Implements the logic for loading a media file from disk.
		*/
		void DecodeVideo(string path);
		/*
		* Frees any of the previously allocated media resources.
		*/
		void Close();

	}; // End of class VideoPlayer.

}; // End of namespace app.



