#include "AppState.h"
#include "OpenComm.h"
#include "core/debug/Log.h"
#include <ImGui/imgui.h>
#include "app/config/ConfigGui.h"
#include "app/gui/widgets/MultilineTextBox.h"

namespace app
{

	bool AppState::s_GuiOncePerTick = false;
	bool AppState::s_MenuItemEnabled = true;
	bool AppState::s_DisplayConfigGui = false;
	bool AppState::s_DisplayLoggerGui = false;


	void AppState::OnEnable(void* usrPtr)
	{

		// Add exit application item.
		MenuItem exitItem{};
		exitItem.label = string(ICON_FA_POWER_OFF " Exit");
		exitItem.enabled = &s_MenuItemEnabled;
		exitItem.selected = nullptr;
		exitItem.onClick = [&]() { OpenComm::Window().SignalClose(); };
		exitItem.shortcut = core::KeyCombo
		{
			{
				core::Key::LeftControl,
				core::KeyState::Down
			},
			{
				core::Key::W,
				core::KeyState::Pressed
			}
		};
		AddMenuItem(m_FileGroupLabel, exitItem);


		// Add hue adjustment item.
		MenuItem configItem{};
		configItem.label = string(ICON_FA_GEAR " Settings");
		configItem.enabled = &s_MenuItemEnabled;
		configItem.selected = &s_DisplayConfigGui;
		configItem.onClick = []() {};
		configItem.shortcut = {};
		AddMenuItem(m_FileGroupLabel, configItem);


		// Toggle logger.
		MenuItem loggerItem{};
		loggerItem.label = string(ICON_FA_TERMINAL " Logger");
		loggerItem.enabled = &s_MenuItemEnabled;
		loggerItem.selected = &s_DisplayLoggerGui;
		loggerItem.onClick = []() { };
		loggerItem.shortcut = {};
		AddMenuItem(m_ViewGroupLabel, loggerItem);




		// Maximum priority for the file group.
		SetMenuItemGroupPriority(m_FileGroupLabel, UINT32_MAX);
		SetMenuItemGroupPriority(m_ProjectGroupLabel, 16);
		SetMenuItemGroupPriority(m_AnalysisGroupLabel, 15);
		SetMenuItemGroupPriority(m_MediaGroupLabel, 14);
		SetMenuItemGroupPriority(m_ViewGroupLabel, 12);
	}

	bool AppState::HandleInput(float64 dt)
	{
		return false;
	}

	void AppState::Gui(float64 dt)
	{
		// Only draw the gui once per tick.
		if (s_GuiOncePerTick) return;

		// Ensure single draw per tick.
		s_GuiOncePerTick = true;

		// Display the hue adjustment window.
		if (s_DisplayConfigGui)
		{
			ImGuiEx::CreateConfigGui(&s_DisplayConfigGui);
		}

		if (s_DisplayLoggerGui)
		{
			if (ImGui::Begin(ICON_FA_TERMINAL " Logger", &s_DisplayLoggerGui))
			{
				ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetColorU32(ImGuiCol_FrameBg));
				ImGuiEx::MultilineTextBox(core::Debug::GetLogs());
				ImGui::PopStyleColor();
			}
			ImGui::End();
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
		if (!OpenComm::StateMachine().MenuBarItemExists(group, item))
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