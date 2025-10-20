#pragma once
#include "types.h"
#include <vector>
#include <ImGui/imgui.h>

namespace app
{

	namespace ImGuiEx
	{
		/*
		* Create a read-only text box for multiple lines of text. Each
		* individual line is rendered using word-wrapping. Text is
		* selectable, and copy-able.
		* @param[in]            lines			Lines to be displayed in the widget.
		* @param[in, optional]  size			Size for the widget.
		*/
		void MultilineTextBox(std::vector<string> lines, ImVec2 size = ImVec2(0, 0));



	}; // End of namespace ImGuiEx.


}; // End of namespace app.