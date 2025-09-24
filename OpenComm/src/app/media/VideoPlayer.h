#pragma once
#include "AudioPlayer.h"
#include "VideoPlayerData.h"
#include "FrameDecodingData.h"
#include <fmod/fmod.hpp>
#include "Thumbnail.h"


namespace app
{

	class VideoPlayer : public AudioPlayer
	{

	public:

		/*
		* Tries to create a video player from the given path.
		* param[in] path				Path to the media file.
		* @returns						Nullptr on faillure.
		*/
		static std::unique_ptr<VideoPlayer> Create(string path);
		/*
		* Constructs a video player from the media data.
		*/
		static std::unique_ptr<VideoPlayer> Create(FrameDecodingData& frameDecodingData, VideoPlayerData& videoPlayerData, AudioData& audioData);

		/*
		* Implements the logic for loading a media file from disk.
		* @param[in] path						Full path to the media file.
		* @param[out] frameDecodingData			Frame decoding data. Filled in on successfull decode.
		* @param[out] videoPlayerData			Video player data. Filled in on successfull decode.
		* @returns								True on successfull decode.
		*/
		static bool SetupVideoDecoder(string path, FrameDecodingData& frameDecodingData, VideoPlayerData& videoPlayerData);


		/*
		* Update the mediaplayer.
		* @param[in] pts				Current presentation time in milliseconds.
		*/
		virtual void Update(int64 pts) override;
		/*
		* Syncs the audio and video whenever playing resumes.
		*/
		virtual void Play() override;
		/*
		* Seek in the media file.
		* @param[in] pts				Presentation time of the desired frame in milliseconds.
		*/
		virtual bool Seek(int64 pts) override;
		/*
		* Sets the playback offset for the video player. Updates the
		* state accordingly.
		*/
		virtual void SetPlaybackOffset(int64 offset, bool seek) override;

		/*
		* Multi-threaded update call.
		*/
		void UpdateMultiThreaded(int64 pts);
		/*
		* Upload the pixels from the last decode to the render texture. Only 
		* call this function from the same thread that created the video player.
		*/
		void UploadFrameToTexture();



		/*
		* Retrieve the frame data for the current frame.
		*/
		const VideoPlayerData& videoPlayerData();

		/*
		* Extract thumbnails from the video.The original video frames are scaled
		* to the dimensions passed by the user. Note that the original ratio is
		* perceived. As such, the output frames may have (slightly) different 
		* width or height.
		* 
		* @param[in] width				Desired frame width in pixels.
		* @param[in] height				Desired frame height in pixels.
		* @param[in] interval			Interval in ms between frames.
		* @returns						Vector containing the thumbnails sorted by
		*								their pts.
		*/
		std::vector<Thumbnail> ExtractThumbnails(uint32 width, uint32 height, uint64 interval);

	protected:

		/*
		* Opens the media player for the media at the given path.
		* @param[in] path				Path to the media file.
		* @param[in] fmodSystem			System used for playback of sound.
		*/
		VideoPlayer(FrameDecodingData frameDecodingData, VideoPlayerData videoPlayerData, AudioData audioData);

		/*
		* Maintains the data for video playback.
		*/
		FrameDecodingData m_FrameDecodingData;
		/*
		* Maintains the data for displaying a video frame.
		*/
		VideoPlayerData m_VideoPlayerData;

		/*
		* Current frame presentation time in ms.
		*/
		int64 m_CurrentFramePresentationTime = 0;
	
		/*
		* Frees any of the previously allocated media resources.
		*/
		void Close();


		/*
		* Split the update method into a thread-safe part for multithreading.
		* This function can be called thread-safe. After successfull decoding
		* of the next frame, call the UploadFrameToTexture() function to
		* pass the pixels to the render texture.
		*/
		bool DecodeNextFrame(int64 pts);
		/*
		* Extract the next frame from the video file. 
		* @param[out] pts				Presentation time that belongs to the next frame. 
		* @returns						True if the next frame should have been decoded according 
		*								to the presentation time AND if decoding was successful. 
		*/
		bool ExtractFrame(int64& pts);
		/*
		* Decodes the pixels in RGBA format for the previously extracted frame.
		* @returns				True if pixels were successfully extracted.
		*/
		bool DecodePixels();

		/*
		* Computes the presentation time of the final video frame.
		* This function does not consider the playback offset.
		*/
		int64 FinalFramePts();

	private:

		/*
		* Indicates if there is memory in the host pixel buffer that
		* is not yet written to the device buffer.
		*/
		bool m_PixelBufferDirty = false;


		/*
		* Force an update step. 
		*/
		void ForceUpdate(int64 pts);

		/*
		* Creates a new OpenGL texture for rendering a frame to the screen.
		*/
		void CreateRenderTexture(uint32& handle, uint32 width, uint32 height);
		/*
		* Uploads the pixels for the current frame to the screen.
		*/
		void UploadFrameToTexture(uint32& handle, uint32 width, uint32 height, std::vector<uint32> pixels);

		/*
		* Video-player specific seek functionality. Allows Seek to be called
		* without updating the AudioPlayer state.
		*/
		bool VideoSeek(int64 pts);

		/*
		* Convert video time base to pts (milliseconds).
		*/
		inline int64 TimeBaseToPts(int64 tb);
		/*
		* Converts pts (milliseconds) to video time base.
		*/
		inline int64 PtsToTimeBase(int64 pts);

		/*
		* Fills the pixel buffer with black, transparent pixels and
		* sets the dirty flag.
		*/
		void ClearPixelBuffer();

	}; // End of class VideoPlayer.

}; // End of namespace app.



