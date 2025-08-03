#pragma once
namespace core
{
	/*
	* Display a windowed information box that pauses the application.
	* @param[in] boxTitle		Title of the message box.
	* @param[in] format			Formatted string displayed in the message box.
	*/
	void DisplayMessage(const char* boxTitle, const char* format, ...);
	/*
	* Display a windowed warning information box that pauses the application.
	* @param[in] boxTitle		Title of the message box.
	* @param[in] format			Formatted string displayed in the message box.
	*/
	void DisplayWarning(const char* boxTitle, const char* format, ...);
	/*
	* Display a windowed error information box that pauses the application.
	* @param[in] boxTitle		Title of the message box.
	* @param[in] format			Formatted string displayed in the message box.
	*/
	void DisplayError(const char* boxTitle, const char* format, ...);

}; // End of namespace core.