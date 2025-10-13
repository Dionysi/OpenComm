#pragma once

#include "app/gui/menubar/MenuItem.h"
#include "core/window/InputHandler.h"
#include <IconFontCppHeaders/IconsFontAwesome7.h>
#include <map>
#include "app/gui/textbox/TextBox.h"

namespace app
{

	class AppState
	{

	private:

		/*
		* Indicate that the GUI drawing function should only be executed once per tick.
		* This value is reset through the ResetTick() function by the app state machine.
		*/
		static bool s_GuiOncePerTick;


	protected:

		/*
		* Menu items associated with the app state.
		*/
		std::map<string, MenuItemGroup> m_MenuItems;
		/*
		* Constant value to pass as pointer to menu bar items to indicate that they are enabled.
		*/
		static bool s_MenuItemEnabled;
		/*
		* Indicates if we should display the
		* adjustment window for the hue gui style.
		*/
		static bool s_DisplayConfigGui;

		/*
		* Parameters for debug logger window.
		*/
		static ImGuiEx::TextBoxParams s_LoggerGuiParams;

		// Default menu item labels
		string m_FileGroupLabel = string(ICON_FA_FILE) + string(" File");
		string m_ProjectGroupLabel = string(ICON_FA_PEN) + string(" Project");
		string m_ViewGroupLabel = string(ICON_FA_EYE) + string(" View");
		string m_MediaGroupLabel = string(ICON_FA_PLAY) + string(" Media");
		string m_AnalysisGroupLabel = string(ICON_FA_MAGNIFYING_GLASS_CHART) + string(" Analsysis");

	public:

		/*
		* Is called when the app switches to the app state.
		* @param[in, optional] usrPtr			State-specific data.
		*/
		virtual void OnEnable(void* usrPtr = nullptr);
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
		virtual bool HandleInput(float64 dt);
		/*
		* State application logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		virtual void Tick(float64 dt) = 0;
		/*
		* State generic drawing logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		virtual void Draw(float64 dt) = 0;
		/*
		* State graphical user interface drawing logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		virtual void Gui(float64 dt);

		/*
		* Add a menu item.
		* @param[in] group			The group under which the item should be displayed.
		* @param[in] item			The menu item that should be displayed.
		*/
		void AddMenuItem(string group, MenuItem item);
		/*
		* Sets the display priority for a menu item group.
		* Whenever the group does not exist, the function does nothing.
		* @param[in] group				Group name.
		* @param[in] priority			Priority value.
		*/
		void SetMenuItemGroupPriority(string group, uint32 priority);

		/*
		* Retrieve the menu items for the app state.
		*/
		std::map<string, MenuItemGroup> GetMenuBarItems();

		/*
		* Indicate that a new tick is starting.
		*/
		static void ResetTick();

	}; // End of class AppState.

}; // End of namespace app.
