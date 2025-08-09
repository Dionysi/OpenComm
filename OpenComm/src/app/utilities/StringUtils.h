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
		std::vector<std::string> SplitString(std::string s, std::string delimiter);

		/*
		* Replaces all occurences of target in s by replacement.
		*/
		std::string ReplaceAllCharacters(std::string s, const char target, const char replacement);

		void StringToLower(std::string& s);

	}; // End of namespace StringUtils.

}; // End of namespace app.