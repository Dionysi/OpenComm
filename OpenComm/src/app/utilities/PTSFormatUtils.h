#pragma once
#include "types.h"

namespace app
{
	namespace PTSFormatUtils
	{
		/*
		* Converts milliseconds to easy readable string for displaying in media GUIs.
		*/
		string MillisecondsToString(int64 pts);

	}; // End of namespace PTSFormatUtils.

} // End of namespace app.

