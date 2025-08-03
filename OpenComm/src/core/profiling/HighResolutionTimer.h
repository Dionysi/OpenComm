#pragma once
#include "types.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace core
{

	/*
	* Basic timer class for timing small 
	*/
	class HighResolutionTimer
	{

	private:
#ifdef _WIN32
		LARGE_INTEGER m_Frequency;
		LARGE_INTEGER m_StartTiming;
#endif


	public:
		/*
		* Starts the timer. You may directly call any
		* of the "Elapsed" functions to get a timing
		* result.
		*/
		HighResolutionTimer();

		/*
		* Restarts the timer.
		*/
		void Restart();

		/*
		* Retrieve the elapsed time since the last call to Start in seconds.
		*/
		float64 ElapsedSeconds();
		/*
		* Retrieve the elapsed time since the last call to Start in microseconds.
		*/
		int64 ElapsedMicroSeconds();
		/*
		* Retrieve the elapsed time since the last call to Start in milliseconds.
		*/
		int64 ElapsedMilliSeconds();
	};

}; // End of namespace core.
