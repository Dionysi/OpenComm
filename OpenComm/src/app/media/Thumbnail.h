#pragma once
#include "types.h"
#include <vector>
#include "FrameDecodingData.h"


namespace app
{

	/*
	* Represents a video thumbnail.
	*/
	struct Thumbnail
	{
		/*
		* Thumbnail width in pixels.
		*/
		uint32 width;
		/*
		* Thumbnail height in pixels.
		*/
		uint32 height;

		/*
		* Position of thumbnail in original media.
		*/
		int64 pts;

		/*
		* Handle to the OpenGL texture used for rendering the pixels to screen.
		*/
		uint32 textureHandle;

	private:

		friend class VideoPlayer;

		/*
		* Extract thumbnails from existing context.
		*/
		static std::vector<Thumbnail> Extract(int32 width, int32 height, int64 interval, FrameDecodingData& decoding);

		/*
		* Convert timebase to milliseconds.
		*/
		static int64 TbToMs(int64 ts, AVRational timebase);
		/*
		* Convert milliseconds to timebase.
		*/
		static int64 MsToTb(int64 ts, AVRational timebase);

		static void CreateTexture(uint32& handle, int32 width, int32 height);

		static void UploadToTexture(uint32& handle, uint32 width, uint32 height, std::vector<uint32> pixels);
	};

}; // End of namespace app.


