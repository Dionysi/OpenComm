#pragma once
#include "types.h"
#include <fmod/fmod.hpp>
#include <vector>
#include <functional>

#include "app/app_states/AppStateMachine.h"
#include "gui/textbox/TextBox.h"

namespace app
{
	class App
	{

	public:
		App();
		~App();

		/*
		* Initialize the application in a separate function such that
		* the global reference in OpenComm is actually set to the app
		* before initialization of other objects (specifically app
		* states).
		*/
		void InitializeStateMachine();

		/*
		* Calls the input method for the FSM.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void HandleInput(float64 dt);
		/*
		* Calls the tick function for the FSM.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Tick(float64 dt);
		/*
		* Calls the drawing logic for the FSM.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Draw(float64 dt);
		/*
		* Calls the gui rendering logic for the FSM.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Gui(float64 dt);

		/*
		* Retrieves the app state machine.
		*/
		AppStateMachine& GetStateMachine();

	private:

		/*
		* Stores the callback function that should be called whenever a menu item is clicked.
		* The callback is queued and executed in the next Tick().
		*/
		std::function<void()> m_QueuedMenuItemClick = nullptr;

		/*
		* Parameters for debug logger window.
		*/
		ImGuiEx::TextBoxParams m_LoggerGuiParams;

		/*
		* FSM for maintaining the application state.
		*/
		std::unique_ptr<AppStateMachine> m_AppFSM;

		/*
		* Create the main docking window for rendering the gui.
		* @param[in] window			Window that is used for rendering the application.
		*/
		void GuiDockingWindow();

		/*
		* Draws a menu item.
		*/
		void DrawMenuItem(MenuItem& item);

		/*
		* Checks if any of the shortcuts is pressed for the menu items.
		*/
		void HandleMenuItemShortcuts(std::vector<MenuItemGroup>& menuItemGroups);

	}; // End of class Editor.

}; // End of namespace app.


