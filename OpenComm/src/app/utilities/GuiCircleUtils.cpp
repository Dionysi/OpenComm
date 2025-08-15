#include "GuiCircleUtils.h"

namespace app
{

	namespace ImGuiEx
	{



		bool ImCircle::Contains(ImVec2& point)
		{
			float32 dx = point.x - center.x;
			float32 dy = point.y - center.y;
			return (dx * dx + dy * dy) <= (radius * radius);
		}


	}; // End of namespace ImGuiEx.

}; // End of namespace app.