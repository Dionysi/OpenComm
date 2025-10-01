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

		/*
		* CPU side pixels.
		*/
		std::vector<uint32> pixels;

		/*
		* Extract thumbnails from existing context.
		*/
		static std::vector<Thumbnail> Extract(int32 width, int32 height, int64 interval, FrameDecodingData& decoding);

		void CreateTexture();

		void UploadToTexture();


	private:

		/*
		* Convert timebase to milliseconds.
		*/
		static int64 TbToMs(int64 ts, AVRational timebase);
		/*
		* Convert milliseconds to timebase.
		*/
		static int64 MsToTb(int64 ts, AVRational timebase);
	};

}; // End of namespace app.


