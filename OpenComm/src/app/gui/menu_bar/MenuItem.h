#pragma once
#include "types.h"
#include <ImGui/imgui.h>
#include <functional>
#include "core/window/InputHandler.h"

namespace app
{

	/*
	* Represents the data required for displaying a menu item.
	*/
	struct MenuItem
	{
		/*
		* Name of the menu item.
		*/
		string label;
		/*
		* Indicates if user interaction is enabled.
		*/
		bool enabled;

		/*
		* Callback function for when the menu item is being clicked.
		*/
		std::function<void()> onClick;
		/*
		* Optional a key-combination used to trigger the callback function.
		*/
		core::KeyCombo shortcut;

	}; // End of struct MenuItem.

	struct MenuItemGroup
	{
		/*
		* Label of the menu item group.
		*/
		string label;

		/*
		* List with menu items for the group.
		*/
		std::vector<MenuItem> items;

	}; // End of struct MenuItemGroup.

}; // End of namespace app.