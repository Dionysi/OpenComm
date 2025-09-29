#include "AppState.h"
#include "OpenComm.h"
#include "app/gui/GuiStyle.h"
#include <ImGui/imgui.h>

namespace app
{

	bool AppState::s_GuiOncePerTick = false;
	bool AppState::s_MenuItemEnabled = true;
	bool AppState::s_DisplayHueAdjustWindow = false;


	void AppState::OnEnable(void* usrPtr)
	{
		// Always add an exit item.
		AddMenuItem
		(
			m_FileGroupLabel,
			{
				string(ICON_FA_POWER_OFF) + string(" Exit"),
				&s_MenuItemEnabled,
				nullptr,
				[&]() { OpenComm::GetWindow().SignalClose(); },
				core::KeyCombo
				{
					{
						core::Key::LeftControl,
						core::KeyState::Down
					},
					{
						core::Key::W,
						core::KeyState::Pressed
					}
				}
			}
		);

		// Always add the option to adjust the hue.
				// View hue adjustment window.
		AddMenuItem
		(
			m_ViewGroupLabel,
			{
				string(ICON_FA_FILE_VIDEO) + string(" Gui Style"),
				&s_MenuItemEnabled,
				&s_DisplayHueAdjustWindow,
				[&]()
				{

				},
				core::KeyCombo
				{

				}
			}
		);


		// Maximum priority for the file group.
		SetMenuItemGroupPriority(m_FileGroupLabel, UINT32_MAX);
		SetMenuItemGroupPriority(m_ProjectGroupLabel, 16);
		SetMenuItemGroupPriority(m_ViewGroupLabel, 12);
	}

	bool AppState::HandleInput(float64 dt)
	{

		//// Do not process any user interaction 
		//// whenever the user is interacting with
		//// the GUI.
		//if (ImGui::IsAnyItemActive()) return false;

		//for (auto& keyval : m_MenuItems)
		//{
		//	for (auto& item : keyval.second.menuItems)
		//	{
		//		// Skip keystrokes without shortcut.
		//		if (item.shortcut.keyStrokes.size() == 0) continue;

		//		if (OpenComm::GetWindow().GetInputHandler().MatchesCombo(item.shortcut))
		//		{
		//			item.onClick();
		//		}
		//	}
		//}

		return false;
	}

	void AppState::Gui(float64 dt)
	{
		// Only draw the gui once per tick.
		if (s_GuiOncePerTick) return;

		// Ensure single draw per tick.
		s_GuiOncePerTick = true;

		// Display the hue adjustment window.
		if (s_DisplayHueAdjustWindow)
		{
			ImGuiEx::CreateHueStyleWindow(&s_DisplayHueAdjustWindow);
		}
	}

	void AppState::AddMenuItem(string group, MenuItem item)
	{
		// Check if the group exists. 
		if (m_MenuItems.find(group) == m_MenuItems.end())
		{
			// Insert empty vector.
			m_MenuItems[group] =
			{
				group,
				0,
				{}
			};
		}

		// Check if the menu item exists in the group.
		if (!OpenComm::GetStateMachine().MenuBarItemExists(group, item))
		{
			// Add menu item to the group.
			m_MenuItems[group].menuItems.push_back(item);
		}

	}

	void AppState::SetMenuItemGroupPriority(string group, uint32 priority)
	{
		// Check if the group exists. 
		if (m_MenuItems.find(group) == m_MenuItems.end())
		{
			return;
		}

		m_MenuItems[group].priority = priority;
	}

	std::map<string, MenuItemGroup> AppState::GetMenuBarItems()
	{
		return m_MenuItems;
	}

	void AppState::ResetTick()
	{
		s_GuiOncePerTick = false;
	}

}; // End of namespace app. 