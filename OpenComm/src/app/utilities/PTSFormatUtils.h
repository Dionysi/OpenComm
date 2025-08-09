#pragma once
#include "types.h"

namespace app
{
	namespace PTSFormatUtils
	{
		/*
		* Converts milliseconds to easy readable string for displaying in media GUIs.
		*/
		string MillisecondsToString(uint64 pts);

	}; // End of namespace PTSFormatUtils.

} // End of namespace app.

