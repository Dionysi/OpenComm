#include "GuiTextScaleUtils.h"
#include <ImGui/imgui_internal.h>

namespace app
{

	namespace ImGuiEx
	{

		ImVec2 ScaleTextSize(string text, ImVec2 area)
		{
			return ImGui::CalcTextSize(text.c_str()) * CalcTextScale(text, area);
		}

		float32 CalcTextScale(string text, ImVec2 area)
		{

			// Calculate the default text size based on the standard font.
			ImVec2 textSize = ImGui::CalcTextSize(text.c_str());

			float32 xscale = area.x / textSize.x;
			float32 yscale = area.y / textSize.y;

			return
				(xscale > 0.0f && yscale > 0.0f) ? ImMin(xscale, yscale) :			// x and y > 0
				(xscale > 0.0f && yscale <= 0.0f) ? xscale :						// x > 0
				(xscale <= 0.0f && yscale > 0.0f) ? yscale :						// y > 0
				1.0f;																// x and y <= 0

		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.