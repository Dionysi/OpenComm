#pragma once
#include "types.h"

namespace app
{

	namespace ImGuiEx
	{
		/*
		* Constructs the ReorderList widget. Each successfull call to BeginReorderList
		* should be followed by exactly one EndReorderList call. 
		* @param[in] id								ImGuiID.
		* @param[in, optional] width				Widget width.
		* @returns									True if successfully initialized the ReorderList.
		*/
		bool BeginReorderList(const char* id, float32 width = 0.0f);
		/*
		* Call after a successfull cal to BeginReorderList().
		* Basically wraps ImGui::EndChild().
		*/
		void EndReorderList();

		/*
		* Create the content area for a reorder list item. After
		* calling this functionality, the user may introduce their 
		* own widgets in this area.
		* On a successful call should be followed up with EndReorderItem().
		*/
		bool BeginReorderItem(float32 itemHeight = 0.0f);
		/*
		* Needs to be called after a successfull BeginReorderItem call.
		* @returns					The index of the item with which the
		*							current item needs to be swapped.
		*							-1 when no swap occurs.
		*/
		int32 EndReorderItem();

	}; // End of namespace ImGuiEx.

}; // End of namespace app.