#include "App.h"

#include <algorithm>

#include <ImGui/imgui.h>
#include <ImGui/imgui_impl_glfw.h>
#include <ImGui/imgui_impl_opengl3.h>

#include "app_states/states/DefaultState.h"
#include "core/debug/Log.h"
#include "OpenComm.h"

using namespace core;

namespace app
{

	App::App()
	{
		m_LoggerGuiParams.open = true;
		m_LoggerGuiParams.title = "Logger";
	}

	App::~App()
	{

	}

	void App::InitializeStateMachine()
	{
		m_AppFSM = std::make_unique<AppStateMachine>();
		m_AppFSM->PushState
		(
			std::make_unique<DefaultState>(),
			nullptr
		);
	}

	void App::HandleInput(float64 dt)
	{
		m_AppFSM->HandleInput(dt);
	}

	void App::Tick(float64 dt)
	{
		if (m_QueuedMenuItemClick)
		{
			m_QueuedMenuItemClick();
			m_QueuedMenuItemClick = nullptr;
		}

		m_AppFSM->Tick(dt);
	}

	void App::Draw(float64 dt)
	{
		m_AppFSM->Draw(dt);
	}

	void App::Gui(float64 dt)
	{
		// feed inputs to dear imgui, start new frame
		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();

		// Render the gui docking window.
		GuiDockingWindow();

		// Render the gui for the app states.
		m_AppFSM->Gui(dt);

		ImGuiEx::TextBox(core::Debug::GetLogs(), m_LoggerGuiParams);

		// Render dear imgui into screen
		ImGui::Render();
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
	}

	AppStateMachine& App::GetStateMachine()
	{
		return *m_AppFSM;
	}


	void App::GuiDockingWindow()
	{
		core::Window& window = OpenComm::GetWindow();

		// Properties for main docking window.
		ImGui::SetWindowPos("main", ImVec2(0.0f, 0.0f));
		ImGui::SetWindowSize("main", ImVec2(window.m_Width, window.m_Height));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

		// Begin docking window.
		if (ImGui::Begin("main", NULL,
			ImGuiWindowFlags_::ImGuiWindowFlags_NoCollapse |
			//ImGuiWindowFlags_::ImGuiWindowFlags_NoDecoration |				// Do not use because docked windows are under the menu bar.
			ImGuiWindowFlags_::ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_::ImGuiWindowFlags_NoBringToFrontOnFocus))
		{

			// Create docking space.
			ImGuiID dockspaceID = ImGui::GetID("main_dock");
			ImGui::DockSpace(dockspaceID, ImVec2(0.0f, 0.0f),
				ImGuiDockNodeFlags_::ImGuiDockNodeFlags_None);


			// Main menu bar.
			if (ImGui::BeginMainMenuBar())
			{

				// Display the menu bar items for the current AppStates.
				std::map<string, MenuItemGroup> menuItems = m_AppFSM->GetCurrentMenuBarItems();

				// Sort menu item groups based on their priority.
				std::vector<MenuItemGroup> sortedGroups;
				sortedGroups.reserve(menuItems.size());
				for (const auto& kv : menuItems)
				{
					sortedGroups.push_back(kv.second);
				}

				// Sort by priority.
				std::sort(sortedGroups.begin(), sortedGroups.end(),
					[](const MenuItemGroup& a, const MenuItemGroup& b)
					{
						return a.priority < b.priority;
					});


				// Handle user input for menu items.
				HandleMenuItemShortcuts(sortedGroups);


				for (auto it = sortedGroups.rbegin(); it != sortedGroups.rend(); ++it)
				{
					// Start the menu group.
					if (ImGui::BeginMenu(it->label.c_str()))
					{
						// Add each of the items.
						for (MenuItem& item : it->menuItems)
						{
							DrawMenuItem(item);
						}
						ImGui::EndMenu();
					}
				}

				ImGui::EndMainMenuBar();
			}
		}

		ImGui::End();
		ImGui::PopStyleVar(2);
	}

	void App::DrawMenuItem(MenuItem& item)
	{
		if (ImGui::MenuItem(item.label.c_str(), item.ShortcutToString().c_str(), item.selected, *item.enabled))
		{

			// Check if sub-menu items.
			if (item.subMenu.size() > 0)
			{
				for (MenuItem& subItem : item.subMenu)
				{
					DrawMenuItem(subItem);
				}
			}
			else
			{
				// Invoke the callback function for the menu item.
				m_QueuedMenuItemClick = item.onClick;

			}
		}
	}

	void App::HandleMenuItemShortcuts(std::vector<MenuItemGroup>& menuItemGroups)
	{
		if (ImGui::IsAnyItemActive()) return;

		core::InputHandler& handler = OpenComm::GetWindow().GetInputHandler();

		for (MenuItemGroup& group : menuItemGroups)
		{
			for (MenuItem& item : group.menuItems)
			{
				// Skip if no keystroke.
				if (item.shortcut.keyStrokes.size() == 0) continue;

				// Check for keystroke.
				if (handler.MatchesCombo(item.shortcut))
				{
					m_QueuedMenuItemClick = item.onClick;

					// Skip checking any other item.
					return;
				}
			}
		}
		
	}


}; // End of namespace app.