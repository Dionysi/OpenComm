#pragma once
#include "types.h"
#include <vector>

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
	};

}; // End of namespace app.


