#include "StringUtils.h"
#include <algorithm>		// std::transform
#include <cctype>			// std::tolower

namespace app
{

	namespace StringUtils
	{

		std::vector<std::string> SplitString(std::string s, std::string delimiter)
		{
			// Vector for return value.
			std::vector<std::string> splits;

			// Search for each of the delimiter tokens in the string.
			do {
				// Find the first delimiter we encounter.
				size_t p = s.find(delimiter);

				// Fetch the sub string.
				splits.push_back(s.substr(0, p));

				// If end of string, break.
				if (p == std::string::npos) break;

				// Remove sub string from the string.
				s.erase(0, p + delimiter.size());

			} while (true);

			return splits;
		}

		std::string ReplaceAllCharacters(std::string s, const char target, const char replacement)
		{
			std::replace(s.begin(), s.end(), target, replacement);

			return s;
		}

		void StringToLower(std::string& s)
		{
			// Transform to lower-case
			std::transform(s.begin(), s.end(), s.begin(), ::tolower);
		}

	}; // End of namespace StringUtils.

}; // End of namespace app.