#pragma once
#include "types.h"
#include <vector>

namespace app
{

	namespace StringUtils
	{

		/*
		* Splits a string by a given delimiter.
		* @param[in] s						String to split.
		* @param[in] delimiter				Characters determining the split.
		* @param[in] keepDelimiter			Indicates whether we should append the delimiter to the end of the splits.
		*/
		std::vector<string> SplitString(string s, string delimiter, bool keepDelimiter = false);

		/*
		* Replaces all occurences of target in s by replacement.
		*/
		string ReplaceAllCharacters(string s, const char target, const char replacement);

		void StringToLower(string& s);

		/*
		* Retrieve the filename from a path.
		*/
		string ExtractFileNameFromUrl(string path);

		/*
		* Strip the zero termination from the end of string if it exists.
		*/
		void StripZeroTermination(string& str);

		/*
		* Convienient function for checking if a string ends with another string.
		*/
		bool EndsWith(string str, string end);

		/*
		* Format a string.
		*/
		string Format(string fmt, ...);

	}; // End of namespace StringUtils.

}; // End of namespace app.