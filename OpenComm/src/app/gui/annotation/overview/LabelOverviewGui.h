#pragma once
#include "types.h"
#include <vector>
#include <functional>

namespace app
{

	namespace ImGuiEx
	{

		struct LabelOverviewGuiParams
		{
			/*
			* Indicates if the window should be drawn.
			*/
			bool* displayWindow;

			/*
			* Callback function that is called whenever two items in the list
			* should swap position.
			*/
			std::function<void(int32, int32)> onItemMove;
			/*
			* Callback fuction for when an item is deleted.
			*/
			std::function<void(int32)> onItemDelete;
			/*
			* Callback fuction for when an item's modify button is clicked.
			*/
			std::function<void(int32)> onItemModify;

			/*
			* Function that is called whenever the user presses the "add item" button.
			*/
			std::function<void()> onItemAdd;
		};

		/*
		* Construct the GUI window for managing the project label list.
		*/
		void CreateLabelOverviewGui(const std::vector<string> options, LabelOverviewGuiParams& params);


	}; // End of namespace ImGuiEx.

}; // End of namespace app.