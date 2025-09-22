#include "StringUtils.h"
#include <algorithm>		// std::transform
#include <cctype>			// std::tolower
#include <glm/glm.hpp>

namespace app
{

	namespace StringUtils
	{

		std::vector<string> SplitString(string s, string delimiter, bool keepDelimiter)
		{
			// Vector for return value.
			std::vector<std::string> splits;

			// Search for each of the delimiter tokens in the string.
			do {
				// Find the first delimiter we encounter.
				uint64 p = s.find(delimiter);

				if (p == std::string::npos)
				{
					splits.push_back(s.substr(0, p));
					break;
				}


				// Fetch substring.
				splits.push_back(s.substr(0, p + (keepDelimiter ? delimiter.size() : 0)));

				// If end of string, break.
				if (p == std::string::npos) break;

				// Remove sub string from the string.
				s.erase(0, p + delimiter.size());

			} while (true);

			return splits;
		}

		string ReplaceAllCharacters(string s, const char target, const char replacement)
		{
			std::replace(s.begin(), s.end(), target, replacement);

			return s;
		}

		void StringToLower(string& s)
		{
			// Transform to lower-case
			std::transform(s.begin(), s.end(), s.begin(), ::tolower);
		}

		string ExtractFileNameFromUrl(string path)
		{
			constexpr const char* replace = "\\", * delimiter = "/";

			// Convert all separators to be uniform.
			path = ReplaceAllCharacters(path, *replace, *delimiter);

			// Split based on the seperator.
			string file = SplitString(path, string(delimiter)).back();

			// Remove file extension and return.
			return SplitString(file, string("."))[0];
		}

		void StripZeroTermination(string& str)
		{
			auto it = std::find(str.begin(), str.end(), '\0');
			if (it != str.end())
			{
				str.erase(it);
			}
		}

		bool EndsWith(string str, string end)
		{
			if (str.size() < end.size()) return false;

			return std::equal(end.rbegin(), end.rend(), str.rbegin());
		}

	}; // End of namespace StringUtils.

}; // End of namespace app.