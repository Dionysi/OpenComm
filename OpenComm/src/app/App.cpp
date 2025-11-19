#include "App.h"
#include "OpenComm.h"

#include <algorithm>

#include <ImGui/imgui.h>
#include <ImGui/imgui_impl_glfw.h>
#include <ImGui/imgui_impl_opengl3.h>

#include "app_states/states/DefaultState.h"
#include "core/debug/Log.h"
#include "OpenComm.h"

// Python
#include <Python.h>

using namespace core;

namespace app
{

	App::App()
	{
		InitPython();
	}

	App::~App()
	{
		if (m_PyThreadState)
		{
			PyThreadState* state = static_cast<PyThreadState*>(m_PyThreadState);
			PyEval_RestoreThread(state);
		}

		if (Py_IsInitialized())
		{
			Py_Finalize();
		}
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

		// Render dear imgui into screen
		ImGui::Render();
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
	}

	AppStateMachine& App::StateMachine()
	{
		return *m_AppFSM;
	}


	void App::GuiDockingWindow()
	{
		core::Window& window = OpenComm::Window();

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
				// Need to be in separate function, otherwise
				// shortcuts will only be tested when a menu
				// is expanded.
				HandleMenuItemShortcuts(sortedGroups);


				for (auto it = sortedGroups.rbegin(); it != sortedGroups.rend(); ++it)
				{
					DrawMenu(it->label, it->menuItems, true);
				}

				ImGui::EndMainMenuBar();
			}
		}

		ImGui::End();
		ImGui::PopStyleVar(2);
	}

	void App::DrawMenu(string label, std::vector<MenuItem>& menuItems, bool enabled)
	{
		if (ImGui::BeginMenu(label.c_str()))
		{
			// Add each of the items to the menu.
			for (MenuItem& item : menuItems)
			{
				// If only item: add as item.
				if (item.subMenu.size() == 0)
				{
					DrawMenuItem(item, item.enabled && enabled);
				}
				// Else add as menu.
				else
				{
					DrawMenu(item.label, item.subMenu, item.enabled && enabled);
				}
			}

			ImGui::EndMenu();
		}
	}

	void App::DrawMenuItem(MenuItem& item, bool enabled)
	{
		if (ImGui::MenuItem(item.label.c_str(), item.ShortcutToString().c_str(), item.selected, *item.enabled && enabled))
		{
			// Invoke the callback function for the menu item.
			m_QueuedMenuItemClick = item.onClick;
		}
	}

	void App::HandleMenuItemShortcuts(std::vector<MenuItemGroup>& menuItemGroups)
	{
		if (ImGui::IsAnyItemActive()) return;


		for (MenuItemGroup& group : menuItemGroups)
		{
			for (MenuItem& item : group.menuItems)
			{
				HandleMenuItemShortcut(item);
			}
		}

	}

	bool App::HandleMenuItemShortcut(MenuItem& item)
	{
		// Check if item active.
		if (!item.enabled) return false;

		// Skip if no keystroke.
		if (item.shortcut.keyStrokes.size() == 0) return false;

		// Check for keystroke.
		core::InputHandler& handler = OpenComm::Window().GetInputHandler();

		// Check if menu item has sub-items.
		if (item.subMenu.size() > 0)
		{
			for (MenuItem& subItem : item.subMenu)
			{
				if (HandleMenuItemShortcut(subItem))
				{
					return true;
				}
			}
		}
		// Handle item combo only if no sub-items.
		else if (handler.MatchesCombo(item.shortcut))
		{
			// Queue callback.
			m_QueuedMenuItemClick = item.onClick;

			// Toggle active bool if present.
			if (item.selected != nullptr) item.selected[0] = !item.selected[0];

			// Skip checking any other item.
			return true;
		}


		return false;
	}

	void App::InitPython()
	{

		// Initialize Python whenever it was not yet initialized.
		if (!Py_IsInitialized())
		{

			PyStatus status;

			// Prepare python pre-configuration.
			PyPreConfig preConfig;

			PyPreConfig_InitPythonConfig(&preConfig);
			preConfig.utf8_mode = 1;
			status = Py_PreInitialize(&preConfig);
			if (PyStatus_Exception(status))
			{
				core::Debug::Log("[App::InitPython] Failed to initialize Python.");
				core::Debug::Log("[App::InitPython] %s", status.err_msg);
				return;
			}

			// Prepare configuration.
			PyConfig config;
			PyConfig_InitPythonConfig(&config);
			config.isolated = 0;          // Allow normal site initialization.
			config.use_environment = 1;   // Permit PYTHON* env vars if present.
			config.parse_argv = 0;        // Manage argv ourselves.
			config.site_import = 1;


			status = PyConfig_SetString(&config, &config.home, L""); // TODO: set from global project settings.
			if (PyStatus_Exception(status))
			{
				core::Debug::Log("[App::InitPython] Failed to set PyConfig.home string.");
				core::Debug::Log("[App::InitPython] %s", status.err_msg);
				PyConfig_Clear(&config);
				return;
			}

			// Initialize python.
			status = Py_InitializeFromConfig(&config);
			if (PyStatus_Exception(status))
			{
				core::Debug::Log("[App::InitPython] Failed to initialize Python from config.");
				core::Debug::Log("[App::InitPython] %s", status.err_msg);
				PyConfig_Clear(&config);
				return;
			}
			PyConfig_Clear(&config);

			PyRun_SimpleString("import sys, os; p=os.getcwd(); "
				"sys.path.append(p) if p not in sys.path else None");


			m_PyThreadState = PyEval_SaveThread();

		}
	}


}; // End of namespace app.