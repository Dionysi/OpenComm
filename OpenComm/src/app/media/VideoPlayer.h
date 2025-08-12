#pragma once
#include "AudioPlayer.h"
#include "VideoPlayerData.h"
#include "FrameDecodingData.h"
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
		* @param[in] pts				Current presentation time in milliseconds.
		*/
		virtual void Update(uint64 pts) override;

		/*
		* Syncs the audio and video whenever playing resumes.
		*/
		virtual void Play() override;

		/*
		* Seek in the media file.
		* @param[in] pts				Presentation time of the desired frame in milliseconds.
		*/
		virtual bool Seek(uint64 pts) override;

		/*
		* Retrieve the frame data for the current frame.
		*/
		const VideoPlayerData& GetVideoPlayerData();

	protected:

		/*
		* Maintains the data for video playback.
		*/
		FrameDecodingData m_FrameDecodingData;
		/*
		* Maintains the data for displaying a video frame.
		*/
		VideoPlayerData m_VideoFrameData;

		/*
		* Current frame presentation time in ms.
		*/
		uint64 m_CurrentFramePresentationTime = 0;
		

		/*
		* Implements the logic for loading a media file from disk.
		*/
		void DecodeVideo(string path);
		/*
		* Frees any of the previously allocated media resources.
		*/
		void Close();

		/*
		* Extract the next frame from the video file. 
		* @param[out] pts				Presentation time that belongs to the next frame. 
		* @returns						True if the next frame should have been decoded according 
		*								to the presentation time AND if decoding was successful. 
		*/
		bool ExtractFrame(uint64& pts);
		/*
		* Decodes the pixels in RGBA format for the previously extracted frame.
		* @returns				True if pixels were successfully extracted.
		*/
		bool DecodePixels();

	private:

		/*
		* Force an update step. 
		*/
		void ForceUpdate(uint64 pts);

		/*
		* Creates a new OpenGL texture for rendering a frame to the screen.
		*/
		void CreateRenderTexture();
		/*
		* Uploads the pixels for the current frame to the screen.
		*/
		void UploadFrameToTexture();

	}; // End of class VideoPlayer.

}; // End of namespace app.



