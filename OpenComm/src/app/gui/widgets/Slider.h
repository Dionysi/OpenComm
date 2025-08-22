#pragma once
#include "types.h"

#define IMGUI_DEFINE_MATH_OPERATORS
#include <ImGui\imgui.h>

namespace app
{

	namespace ImGuiEx
	{
		/*
		* Constructs a custom slider widget without a label.
		* @returns					True whenever the user interacts with the widget.
		*/
		bool Slider(float32& v, float32 min, float32 max, float32 defaultValue, ImVec2 size = ImVec2{ 0.0f, 0.0f });

	}; // End of namespace ImGuiEx.

}; // End of namespace app. 