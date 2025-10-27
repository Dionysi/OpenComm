#pragma once
#include "types.h"
#include <ImGui/imgui.h>

namespace app
{

	namespace ImGuiEx
	{

		/*
		* Creates a multi-line input text box for simple text editing 
		* of a string. The textbox automatically applies basic word-
		* wrapping whenever a text line exceeds the widget boundaries.
		* 
		* Only when the user finishes editing the text, does the widget
		* return true. The edited text is then passed through the text 
		* parameter.
		* @param[in, out] text						Text to be (initially) displayed
		*											in the widget. When the user edited
		*											the text, the container is updated
		*											with the edited text.
		* @param[in, optional] size					Size for the widget.
		* @param[in, optional] readOnly				Creates a read-only textbox when true.
		* @param[in, optional] trueOnType			Returns true whenever the user types, 
		*											rather than when they press enter.
		* @returns									True if the text was edited. False 
		*											otherwise.
		*/
		bool InputTextBox(string& text, ImVec2 size = ImVec2(0, 0), bool readOnly = false, bool trueOnType = false, ImGuiCol backgroundCol = ImGuiCol_FrameBg);


	}; // End of namespace ImGuiEx.

}; // End of namespace app.