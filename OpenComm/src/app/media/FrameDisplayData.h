 #pragma once
#include "types.h"
#include <vector>

namespace app
{

	/*
	* Maintains the data for displaying a video frame.
	*/
	struct FrameDisplayData
	{

		/*
		* Width of a video frame in pixels.
		*/
		uint32 frameWidth;
		/*
		* Height of a video frame in pixels.
		*/
		uint32 frameHeight;
		
		/*
		* Stores the pixel data in 32-bit RGBA format
		* (8 bits per channel).
		*/
		std::vector<uint32> pixelsRGBA;
		/*
		* Handle to the OpenGL texture used for rendering the pixels to screen.
		*/
		uint32 textureHandle; 

		/*
		* Total frames in the video.
		*/
		uint32 nbFrames;
		/*
		* Duration of the video in milliseconds.
		*/
		int64 duration;
		/*
		* Video frame rate.
		*/
		Rational frameRate;

	}; // End of struct VideoFrameData.

}; // End of namespace app.