#pragma once
#include "types.h"
#include <vector>

namespace app
{

	namespace StringUtils
	{

		/*
		* Splits a string by a given delimiter.
		*/
		std::vector<string> SplitString(string s, string delimiter);

		/*
		* Replaces all occurences of target in s by replacement.
		*/
		string ReplaceAllCharacters(string s, const char target, const char replacement);

		void StringToLower(string& s);

		/*
		* Retrieve the filename from a path.
		*/
		string ExtractFileNameFromUrl(string path);

	}; // End of namespace StringUtils.

}; // End of namespace app.