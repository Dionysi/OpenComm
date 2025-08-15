#include "AppState.h"

namespace app
{

	InteractionBarrier AppState::s_InteractionBarrier = InteractionBarrier();
	bool AppState::s_MenuItemEnabled = true;
	


	AppState::AppState(std::vector<MenuItemGroup> menuItems)
		: m_MenuBarItems(menuItems)
	{

	}

	bool AppState::HandleInput(float64 dt, core::Window& window)
	{
		for (auto& group : m_MenuBarItems)
		{
			for (auto& item : group.items)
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

	std::vector<MenuItemGroup> AppState::GetMenuBarItems()
	{
		return m_MenuBarItems;
	}

}; // End of namespace app.