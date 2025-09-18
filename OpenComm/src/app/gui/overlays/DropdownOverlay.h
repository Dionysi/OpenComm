#pragma once
#include "types.h"
#include <functional>
#include <vector>

namespace app
{

	namespace ImGuiEx
	{
		struct DropdownOverlayParams
		{
			/*
			* Label to display next to the dropdown widget.
			*/
			string dropdownLabel;

			/*
			* Options to display in the dropdown.
			*/
			std::vector<string> options;
			/*
			* Currently selected option.
			*/
			int32 selected;
			

			/*
			* Callback function for when the user presses the OK button.
			* @param[in] uint32							Selected option
			* @param[in] std::vector<string>			Option available in the dropdown.
			*/
			std::function<void(uint32, std::vector<string>)> onOK;
			/*
			* Callback function for when the user pressed the cancel button.
			*/
			std::function<void()> onCancel;
		};

		/*
		* Constructs an overlay window for inputting text with an OK and Cancel button.
		*/
		void DropdownOverlay(string title, const DropdownOverlayParams& params);


	}; // End of namespace ImGuiEx.

}; // End of namespace app.