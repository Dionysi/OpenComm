#pragma once
#include "types.h"
#include <vector>
#include <functional>
#include <ImGui/imgui.h>


namespace app
{
	namespace ImGuiEx
	{

		/*
		* Parameters for constructing the re-order list.
		*/
		struct ReorderListParams
		{
			/*
			* Callback function that is called whenever two items in the list
			* should swap position.
			*/
			std::function<void(int32, int32)> onItemSwap;
			/*
			* Callback fuction for when an item is deleted.
			*/
			std::function<void(int32)> onItemDelete;
			/*
			* Callback fuction for when an item's modify button is clicked.
			*/
			std::function<void(int32)> onItemModify;
		};

		/*
		* Constructs a list that enables re-ordering of elements.
		* @param[in] list					List of items to display.
		* @param[in] params					Callback functions for handling user interaction.
		* @param[in, optional] size			Widget size.
		* @param[in, optional] id			Optional set custom widget id. 
		*/
		void ReorderList(const std::vector<string>& list, const ReorderListParams& params, ImVec2 size = ImVec2(), string id = string(""));


	}; // End of namespace ImGuiEx.


}; // End of namespace app.
