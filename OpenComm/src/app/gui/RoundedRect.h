#pragma once
#include "types.h"
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>

namespace app
{

	namespace ImGuiEx
	{

		enum DrawRoundedRectFlags
		{
			None = 0,
			Top = (1 << 0),
			Bottom = (1 << 1),
			Left = (1 << 2),
			Right = (1 << 3),
			All = Top | Bottom | Left | Right
		};

		/*
		* Draws the edges for a rounded rectangle to highlight only one of the borders.
		* Adds draw commands to specific drawlist.
		*/
		void DrawRoundedRectEdges(ImVec2 p_min, ImVec2 p_max, float32 rounding, ImU32 color, float32 thickness, DrawRoundedRectFlags flags, ImDrawList* drawlist = nullptr);

	}; // End of namespace ImGuiEx.

}; // End of namespace app.