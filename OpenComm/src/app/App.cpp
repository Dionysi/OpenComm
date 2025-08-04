#include "App.h"

#include <ImGui/imgui.h>
#include <ImGui/imgui_impl_glfw.h>
#include <ImGui/imgui_impl_opengl3.h>

#include "app_states/DefaultAppState.h"
#include "core/debug/Log.h"

using namespace core;

namespace app
{

	App::App(Window& window, FMOD::System& fmodSystem)
	{
		MenuItemGroup group
		{
			"\xef\x85\x9b File",
			{}
		};

		MenuItem exit
		{
			"\xef\x80\x91 Exit",
			true,
			[&]() { window.SignalClose(); },
			core::KeyCombo
			{
				{}
			}
		};

		group.items.push_back(exit);

		m_AppFSM = std::make_unique<AppFSM>(std::make_unique<DefaultAppState>(std::vector<MenuItemGroup>{ group }, fmodSystem));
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
				std::vector<MenuItemGroup> menuItemGroups = m_AppFSM->GetCurrentMenuBarItems();

				for (const MenuItemGroup& group : menuItemGroups)
				{
					// Start the menu group.
					if (ImGui::BeginMenu(group.label.c_str()))
					{
						// Add each of the items.
						for (const MenuItem& item : group.items)
						{
							// TODO: display shortcut. 
							if (ImGui::MenuItem(item.label.c_str()))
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