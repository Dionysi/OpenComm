#include "RoundedRect.h"

namespace app
{

	namespace ImGuiEx
	{

		void DrawRoundedRectEdges(ImVec2 p_min, ImVec2 p_max, float32 rounding, ImU32 color, float32 thickness, DrawRoundedRectFlags flags, ImDrawList* drawlist)
		{
			ImGuiWindow* window = ImGui::GetCurrentWindow();
			if (window->SkipItems)
				return;

			const ImVec2 size = p_max - p_min;
			if (size.x <= 0.0f || size.y <= 0.0f)
				return;

			rounding = ImMin(rounding, ImMin(size.x, size.y) * 0.5f);

			p_min += ImVec2(0.50f, 0.50f);
			p_max -= ImVec2(0.49f, 0.49f);

			const float ofs = thickness * 0.5f;
			const float r = ImMax(0.0f, rounding - ofs);


			if (drawlist == nullptr)
			{
				drawlist = window->DrawList;
			}

			// Top
			if (flags & DrawRoundedRectFlags::Top)
			{
				drawlist->PathArcToFast(ImVec2(p_min.x + rounding + ofs, p_min.y + rounding + ofs), rounding, 6, 9);		// Top-left corner.
				drawlist->PathArcToFast(ImVec2(p_max.x - rounding - ofs, p_min.y + rounding + ofs), rounding, 9, 12);		// Top-right corner.
				drawlist->PathStroke(color, ImDrawFlags_::ImDrawFlags_RoundCornersTop, thickness);
			}

			// Bottom
			if (flags & DrawRoundedRectFlags::Bottom)
			{
				drawlist->PathArcToFast(ImVec2(p_max.x - rounding - ofs, p_max.y - rounding - ofs), rounding, 0, 3);		// Bottom-right corner.
				drawlist->PathArcToFast(ImVec2(p_min.x + rounding + ofs, p_max.y - rounding - ofs), rounding, 3, 6);		// Bottom-left corner.
				drawlist->PathStroke(color, ImDrawFlags_::ImDrawFlags_RoundCornersBottom, thickness);
			}

			// Right
			if (flags & DrawRoundedRectFlags::Right)
			{
				drawlist->PathArcToFast(ImVec2(p_max.x - rounding - ofs, p_min.y + rounding + ofs), rounding, 9, 12);		// Top-right corner.
				drawlist->PathArcToFast(ImVec2(p_max.x - rounding - ofs, p_max.y - rounding - ofs), rounding, 0, 3);		// Bottom-right corner.
				drawlist->PathStroke(color, ImDrawFlags_::ImDrawFlags_RoundCornersRight, thickness);
			}
			// Left
			if (flags & DrawRoundedRectFlags::Left)
			{
				drawlist->PathArcToFast(ImVec2(p_min.x + rounding + ofs, p_max.y - rounding - ofs), rounding, 3, 6);		// Bottom-left corner.
				drawlist->PathArcToFast(ImVec2(p_min.x + rounding + ofs, p_min.y + rounding + ofs), rounding, 6, 9);		// Top-left corner.
				drawlist->PathStroke(color, ImDrawFlags_::ImDrawFlags_RoundCornersLeft, thickness);
			}
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.