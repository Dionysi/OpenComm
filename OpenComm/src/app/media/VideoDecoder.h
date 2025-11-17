#pragma once
#include "types.h"
#include "FrameDisplayData.h"
#include "FrameDecodingData.h"
#include "Thumbnail.h"

namespace app
{

	class VideoDecoder
	{

	public:

		/*
		* Tries to create a video decoder for the file at the given path.
		* @param[in] path			Path to the video file.
		* @returns					Nullptr whenever the file:
		*							- Does not exist;
		*							- Does not contain a supported video decoder;
		*/
		static std::unique_ptr<VideoDecoder> Create(string path);
		/*
		* Extract video decoding data from the video file at the given path.
		* @param[in] path						Path to the video file.
		* @param[out] frameDecodingData			Data required for frame decoding.
		* @param[out] frameDisplayData			Data required for displaying a frame.
		*/
		static bool SetupVideoDecoder(string path, FrameDecodingData& frameDecodingData, FrameDisplayData& frameDisplayData);

		/*
		* Clean previously allocated resources.
		*/
		~VideoDecoder();

		/*
		* Update the mediaplayer.
		* @param[in] pts				Current presentation time in milliseconds.
		*/
		void Update(int64 pts);
		/*
		* Seek in the video file. Note that this can be slow whenever we do not 
		* exactly seek to a keyframe.
		* @param[in] pts			Presentation time of the desired frame in milliseconds.
		* @returns					True if the desired frame could be found.
		*/
		bool Seek(int64 pts);

		
		/*
		* Retrieve the duration of the video in ms.
		*/
		int64 GetVideoDuration() const;
		/*
		* Retrieve the frame data for the current frame.
		*/
		const FrameDisplayData& GetFrameDisplayData() const;

	private:

		/*
		* Stores the data required for decoding video frames.
		*/
		FrameDecodingData m_FrameDecodingData;
		/*
		* Stores the data required for presenting a frame to the screen.
		*/
		FrameDisplayData m_FrameDisplayData;

		/*
		* Presentation timestamp of the last decoded frame.
		*/
		int64 m_CurrentPts = 0;

		/*
		* Initialize the VideoDecoder with valid FrameDecodingData and FrameDisplayData
		* structs. The constructor is only called from the Create function.
		*/
		VideoDecoder(FrameDecodingData frameDecodingData, FrameDisplayData frameDisplayData);

		/*
		* Decodes the next frame in the video and extracts pixels.
		* Updates the current frame pts as well.
		* @returns					true on success.
		*/
		bool DecodeNextFrame();
		/*
		* Extracts the data for the decoded frame.
		* @param[out] pts			Presentation timestamp for the extracted frame.
		* @returns					true on success.
		*/
		bool ExtractFrame(int64& pts);
		/*
		* Decodes the pixels in RGBA format for the previously extracted frame.
		* @returns				True if pixels were successfully extracted.
		*/
		bool ExtractPixelsFromLastFrame();

		/*
		* Computes the presentation time of the final video frame.
		* This function does not consider the playback offset.
		*/
		int64 FinalFramePts();

		/*
		* Creates a new OpenGL texture for rendering a frame to the screen.
		*/
		void CreateRenderTexture(uint32& handle, uint32 width, uint32 height);
		/*
		* Uploads the pixels for the current frame to the screen.
		*/
		void UploadFrameToTexture(uint32& handle, uint32 width, uint32 height, std::vector<uint32> pixels);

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


	}; // End of class VideoDecoder.


}; // End of namespace app.