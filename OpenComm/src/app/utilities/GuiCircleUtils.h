#pragma once
#include "types.h"
#include <ImGui/imgui.h>

namespace app
{

	namespace ImGuiEx
	{

		struct ImCircle
		{
			ImVec2 center;
			float32 radius;

			bool Contains(ImVec2& point);
		};

	}; // End of namespace ImGuiEx.

}; // End of namespace app.