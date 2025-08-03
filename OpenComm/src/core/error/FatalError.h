#pragma once
#include "types.h"

#define ERROR(format, ...) \
    core::error::FatalErrorImpl(__FILE__, __LINE__, format, ##__VA_ARGS__)

namespace core
{
	namespace error
	{
		/*
		* Display an error message in a windowed box and terminate the application.
		* Call this function upon encountering a fatal error in your code.
		* @param[in] errorCode				Error code with which the application should terminate.
		* @param[in] format					Formatted string with error code.
		*/
		void FatalErrorImpl(const char* file, int32 line, const char* format, ...);


	}; // End of namespace error.

}; // End of namespace core.