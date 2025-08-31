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

		//m_AppFSM = std::make_unique<AppStateMachine>
		//	(
		//		std::make_unique<MediaPlayerState>
		//		( 
		//			window
		//		)
		//	);
		m_AppFSM = std::make_unique<AppStateMachine>();
		m_AppFSM->PushState
		(
			std::make_unique<DefaultState>(),
			nullptr
		);

		m_LoggerGuiParams.open = true;
		m_LoggerGuiParams.title = "Logger";

		core::Debug::Log("Test 123");
		core::Debug::Log("Lorem Ipsum");
		core::Debug::Log
		(
			"// feed inputs to dear imgui, start new frame\nImGui_ImplOpenGL3_NewFrame();\nImGui_ImplGlfw_NewFrame();\nImGui::NewFrame();\n\n// Render the gui docking window.\nGuiDockingWindow();");
		core::Debug::Log
		("Lorem Ipsum is simply dummy text of the printing and typesetting \
industry. Lorem Ipsum has been the industry's standard dummy text ever \
since the 1500s, when an unknown printer took a galley of type and scrambled \
it to make a type specimen book. It has survived not only five centuries, but \
also the leap into electronic typesetting, remaining essentially unchanged. It \
was popularised in the 1960s with the release of Letraset sheets containing \
Lorem Ipsum passages, and more recently with desktop publishing software like \
Aldus PageMaker including versions of Lorem Ipsum.");
	}

	App::~App()
	{

	}

	void App::HandleInput(float64 dt)
	{
		m_AppFSM->HandleInput(dt);
	}

	void App::Tick(float64 dt)
	{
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


				for (auto it = sortedGroups.rbegin(); it != sortedGroups.rend(); ++it)
				{
					// Start the menu group.
					if (ImGui::BeginMenu(it->label.c_str()))
					{
						// Add each of the items.
						for (MenuItem& item : it->menuItems)
						{
							if (ImGui::MenuItem(item.label.c_str(), item.ShortcutToString().c_str(), item.selected, *item.enabled))
							{
								// Invoke the callback function for the menu item.
								item.onClick();
							}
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


}; // End of namespace app.