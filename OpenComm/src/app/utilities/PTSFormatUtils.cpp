#include "PTSFormatUtils.h"


#include <ImGui/imgui_internal.h>

namespace app
{
	namespace PTSFormatUtils
	{
		string MillisecondsToString(uint64 pts)
		{


			uint64 ms = pts % 1000;
			uint64 ss = (pts / 1000) % 60;
			uint64 mm = (pts / 60'000) % 60;
			uint64 hh = (pts / 3'600'000);

			string tstring;
			tstring.resize(13);

			ImFormatString(tstring.data(), tstring.size(), "%02llu:%02llu:%02llu:%03llu", hh, mm, ss, ms);


			return tstring;

			//return std::to_string(hh )+ ":" + std::to_string(mm )+ ":" + std::to_string(ss )+ ":" + std::to_string(ms);
		}
	}; // End of namespace PTSFormatUtils.

} // End of namespace app.