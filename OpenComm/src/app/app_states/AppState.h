#pragma once

#include "app/gui/menu_bar/MenuItem.h"
#include "core/window/InputHandler.h";
#include "core/window/Window.h";
#include "InteractionBarrier.h"
#include <map>

namespace app
{

	class AppState
	{

	protected:

		/*
		* Menu items associated with the app state.
		*/
		std::map<string, std::vector<MenuItem>> m_MenuItems;

		/*
		* Global barrier used to claim the right to gui interaction
		* between different app states.
		*/
		static InteractionBarrier s_InteractionBarrier;

		/*
		* Constant value to pass as pointer to menu bar items to indicate that they are enabled.
		*/
		static bool s_MenuItemEnabled;

	public:

		/*
		* Is called when the app switches to the app state.
		* @param[in, optional] usrPtr			State-specific data.
		*/
		virtual void OnEnable(void* usrPtr = nullptr) = 0;
		/*
		* Is called when the app switches to a different app-state.
		* @param[in, optional] usrPtr			State-specific data.
		*/
		virtual void OnDisable(void* usrPtr = nullptr) = 0;

		/*
		* Handles user-input for the state.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		* @returns					True if the state should intercept any user input logic for the lower-level states.
		*/
		virtual bool HandleInput(float64 dt, core::Window& window);
		/*
		* State application logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		virtual void Tick(float64 dt, core::Window& window) = 0;
		/*
		* State generic drawing logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		virtual void Draw(float64 dt, core::Window& window) = 0;
		/*
		* State graphical user interface drawing logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		virtual void Gui(float64 dt, core::Window& window) = 0;

		/*
		* Add a menu item.
		* @param[in] group			The group under which the item should be displayed.
		* @param[in] item			The menu item that should be displayed.
		*/
		void AddMenuItem(string group, MenuItem item);

		/*
		* Retrieve the menu items for the app state.
		*/
		std::map<string, std::vector<MenuItem>> GetMenuBarItems();

	}; // End of class AppState.

}; // End of namespace app.
