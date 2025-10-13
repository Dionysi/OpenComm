#include "Dropdown.h"
#include <ImGui/imgui.h>

namespace app
{
	namespace ImGuiEx
	{


		bool Dropdown(const std::vector<string> options, string current, int32& selected)
		{

			// Find the index of the currently selected label.
			auto it = std::find(options.begin(), options.end(), current);

			if (it == options.end())
			{
				selected = 0;
				//return false;
			}
			else
			{
				selected = it - options.begin();
			}

			return Dropdown(options, selected);
		}

		bool Dropdown(const std::vector<string> options, int32& selected)
		{

			if (selected < 0 || selected >= options.size()) return false;

			if (options.size() == 0) return false;

			if (!ImGui::BeginCombo("##dropdownex_id", options[selected].c_str(), ImGuiComboFlags_NoArrowButton)) return false;

			bool interacted = false;

			for (int32 i = 0; i < options.size(); i++)
			{
				// Check if currently active.
				bool current = i == selected;

				if (ImGui::Selectable((options[i] + string("##dropdownex_item_") + std::to_string(i)).c_str(), current))
				{
					selected = i;
					interacted = true;
				}

				// Set initial focus when opening the combo (scrolling + for keyboard navigation support).
				if (current) ImGui::SetItemDefaultFocus();
			}


			ImGui::EndCombo();

			return interacted;
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.


