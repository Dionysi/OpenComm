#include "FatalError.h"
#include "Message.h"
#include <stdlib.h>
#include <cstdio>
#include <cstdarg>


namespace core
{

	namespace error
	{

		void FatalErrorImpl(const char* file, int32 line, const char* format, ...)
		{
			char buffer[2048];

			va_list args;
			va_start(args, format);
			vsnprintf(buffer, sizeof(buffer), format, args);
			va_end(args);

			DisplayError("Fatal error", "%s\nfile: %s, line: %d\n", buffer, file, line);

			exit(-1);
		}

	}; // End of namespace error.

}; // End of namespace core.