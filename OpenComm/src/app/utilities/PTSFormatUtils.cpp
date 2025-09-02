#include "PTSFormatUtils.h"


#include <ImGui/imgui_internal.h>
#include <glm/common.hpp>

namespace app
{
	namespace PTSFormatUtils
	{
		string MillisecondsToString(int64 pts)
		{
			bool negative = pts < 0;

			pts = glm::abs(pts);

			int64 ms = pts % 1000;
			int64 ss = (pts / 1000) % 60;
			int64 mm = (pts / 60'000) % 60;
			int64 hh = (pts / 3'600'000);

			string tstring;
			tstring.resize(negative ? 15 : 13);

			string fmt = negative ? string("-%02lld:%02lld:%02lld:%03lld") : string("%02lld:%02lld:%02lld:%03lld");
			ImFormatString(tstring.data(), tstring.size(), fmt.c_str(), hh, mm, ss, ms);


			return tstring;
		}
	}; // End of namespace PTSFormatUtils.

} // End of namespace app.