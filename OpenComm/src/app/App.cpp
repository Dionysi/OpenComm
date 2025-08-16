#include "App.h"

#include <ImGui/imgui.h>
#include <ImGui/imgui_impl_glfw.h>
#include <ImGui/imgui_impl_opengl3.h>

#include "app_states/MediaPlayerState.h"
#include "app_states/DefaultState.h"
#include "core/debug/Log.h"

using namespace core;

namespace app
{

	App::App(Window& window)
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
			std::make_unique<DefaultState>
			(
				m_AppFSM.get(),
				window
			),
			nullptr
		);
	}

	App::~App()
	{

	}

	void App::HandleInput(float64 dt, Window& window)
	{
		m_AppFSM->HandleInput(dt, window);
	}

	void App::Tick(float64 dt, Window& window)
	{
		m_AppFSM->Tick(dt, window);
	}

	void App::Draw(float64 dt, Window& window)
	{
		m_AppFSM->Draw(dt, window);
	}

	void App::Gui(float64 dt, Window& window)
	{
		// feed inputs to dear imgui, start new frame
		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();

		// Render the gui docking window.
		GuiDockingWindow(window);

		// Render the gui for the app states.
		m_AppFSM->Gui(dt, window);

		// Render dear imgui into screen
		ImGui::Render();
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
	}

	void App::GuiDockingWindow(Window& window)
	{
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
				std::map<string, std::vector<MenuItem>> menuItems = m_AppFSM->GetCurrentMenuBarItems();

				for (auto it = menuItems.rbegin(); it != menuItems.rend(); ++it)
				{
					// Start the menu group.
					if (ImGui::BeginMenu(it->first.c_str()))
					{
						// Add each of the items.
						for (MenuItem& item : it->second)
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