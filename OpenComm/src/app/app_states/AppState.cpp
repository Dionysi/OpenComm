#include "AppState.h"

namespace app
{

	InteractionBarrier AppState::s_InteractionBarrier = InteractionBarrier();

	bool AppState::s_MenuItemEnabled = true;

	bool AppState::HandleInput(float64 dt, core::Window& window)
	{
		for (auto& keyval : m_MenuItems)
		{
			for (auto& item : keyval.second)
			{
				// Skip keystrokes without shortcut.
				if (item.shortcut.keyStrokes.size() == 0) continue;

				if (window.GetInputHandler().MatchesCombo(item.shortcut))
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
			m_MenuItems[group] = std::vector<MenuItem>();
		}

		// Add menu item to the group.
		m_MenuItems[group].push_back(item);
	}

	std::map<string, std::vector<MenuItem>> AppState::GetMenuBarItems()
	{
		return m_MenuItems;
	}

}; // End of namespace app. 