#pragma once
#include "types.h"
#include <ImGui/imgui.h>

namespace app
{

	namespace ImGuiEx
	{

		/*
		* Compute the actual text size based on the text and the area
		* in which the text should fit.
		* @param[in] text			Text to be displayed.
		* @param[in] area			The area size that the text should be rendered inside of.
		* @returns					The actual size of the text.
		*/
		ImVec2 ScaleTextSize(string text, ImVec2 area);

		/*
		* Calculate the scale by which the given text should be scaled to
		* fit in the given area. 
		* @param[in] text			Text to be displayed.
		* @param[in] area			The area size that the text should be rendered inside of.
		* @returns					The scale by which the text should be scaled to fit inside
									the given area.
		*/
		float32 CalcTextScale(string text, ImVec2 area);


	}; // End of namespace ImGuiEx.

}; // End of namespace app.