#pragma once
#include "types.h"
#include <vector>
#include <ImGui/imgui.h>

namespace app
{
	namespace ImGuiEx
	{

		/*
		* Construct a dropdown widget.
		* @param[in] options				Option labels to display.
		* @param[in] current				The currently selected option. Stores the new
		*									selected option on user interaction.
		* @param[out] selected				Stores the new selected item index on interaction.
		* @returns							True if the user changed the selected label.
		*/
		bool Dropdown(const std::vector<string> options, string current, int32& selected);
		/*
		* Construct a dropdown widget.		
		* @param[in] options				Option labels to display.
		* @param[in, out] selected			The index of the currently selected option. 
		*									Stores the new selected item index on interaction.
		* @returns							True if the user changed the selected label.
		*/
		bool Dropdown(const std::vector<string> options, int32& selected);

	}; // End of namespace ImGuiEx.

}; // End of namespace app.


