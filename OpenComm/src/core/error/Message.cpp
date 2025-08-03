#include "Message.h"
#include "types.h"
#include <stdio.h>

#ifdef _WIN32
#include <Windows.h>
#endif

namespace core
{
	void DisplayMessage(const char* boxTitle, const char* format, ...)
	{
		char buffer[2048];
		va_list args;
		va_start(args, format);
		vsnprintf(buffer, sizeof(buffer), format, args);
		va_end(args);

#ifdef _WIN32
		// Display the message in a box.
		MessageBoxA(NULL, buffer, boxTitle, MB_OK | MB_ICONINFORMATION);
#endif

	}

	void DisplayWarning(const char* boxTitle, const char* format, ...)
	{
		char buffer[2048];
		va_list args;
		va_start(args, format);
		vsnprintf(buffer, sizeof(buffer), format, args);
		va_end(args);

#ifdef _WIN32
		// Display the message in a box.
		MessageBoxA(NULL, buffer, boxTitle, MB_OK | MB_ICONWARNING);
#endif

	}

	void DisplayError(const char* boxTitle, const char* format, ...)
	{
		char buffer[2048];
		va_list args;
		va_start(args, format);
		vsnprintf(buffer, sizeof(buffer), format, args);
		va_end(args);

#ifdef _WIN32
		// Display the message in a box.
		MessageBoxA(NULL, buffer, boxTitle, MB_OK | MB_ICONERROR);
#endif

	}

}; // End of namespace core.