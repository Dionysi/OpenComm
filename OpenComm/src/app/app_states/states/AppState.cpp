#include "AppState.h"
#include "OpenComm.h"
#include <ImGui/imgui.h>

namespace app
{

	bool AppState::s_MenuItemEnabled = true;

	bool AppState::HandleInput(float64 dt)
	{
		// Do not process any user interaction 
		// whenever the user is interacting with
		// the GUI.
		if (ImGui::IsAnyItemActive()) return false;

		for (auto& keyval : m_MenuItems)
		{
			for (auto& item : keyval.second.menuItems)
			{
				// Skip keystrokes without shortcut.
				if (item.shortcut.keyStrokes.size() == 0) continue;

				if (OpenComm::GetWindow().GetInputHandler().MatchesCombo(item.shortcut))
				{
					item.onClick();
				}
			}
		}

		return false;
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

		// Add menu item to the group.
		m_MenuItems[group].menuItems.push_back(item);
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

}; // End of namespace app. 