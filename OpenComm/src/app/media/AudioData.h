#pragma once
#include "types.h"
#include <vector>

namespace app
{
	/*
	* Contains the data for playing an audio track.
	*/
	struct AudioData
	{		
		/*
		* Number of audio channels.
		*/
		uint64 nbChannels;
		/*
		* Number of samples per second.
		*/
		uint64 sampleRate;

		/*
		* Raw audio samples in 16-bit signed integer. The samples
		* are stored interleaved:
		* 
		* [s0:ch0, s0:ch1, s1:ch0, s1:ch1, ..., sn:ch0, sn:ch1]
		* 
		*/
		std::vector<int16> samples;
	};

}; // End of namespace app.