#include "AppStateMachine.h"
#include <map>
#include <iterator>

namespace app
{
	AppStateMachine::AppStateMachine()
	{

	}

	AppStateMachine::AppStateMachine(std::unique_ptr<AppState> state, void* usrPtr)
	{
		PushState(std::move(state), usrPtr);
	}

	AppStateMachine::~AppStateMachine()
	{
		while (m_StateStack.size() > 0)
		{
			PopState(nullptr);
		}
	}


	void AppStateMachine::PushState(std::unique_ptr<AppState> state, void* usrPtr)
	{
		m_StateStack.push_back(std::move(state));
		m_StateStack.back()->OnEnable(usrPtr);
	}

	void app::AppStateMachine::PopState(void* usrPtr)
	{
		m_StateStack.back()->OnDisable(usrPtr);
		m_StateStack.pop_back();
	}

	void app::AppStateMachine::ReplaceTop(std::unique_ptr<AppState> state, void* usrPtrOld, void* usrPtrNew)
	{
		// Pop the previous state from the stack.
		PopState(usrPtrOld);
		// Push the new state on top of the stack.
		PushState(std::move(state), usrPtrNew);
	}

	void AppStateMachine::ReplaceStack(std::unique_ptr<AppState> state, void* usrPtrOld, void* usrPtrNew)
	{
		// Pop all previous states on the stack.
		while (m_StateStack.size() > 0)
		{
			PopState(usrPtrOld);
		}

		// Push the new state to the stack.
		PushState(std::move(state), usrPtrNew);
	}

	AppState* AppStateMachine::GetCurrentState()
	{
		return m_StateStack.back().get();
	}

	std::map<string, std::vector<MenuItem>> AppStateMachine::GetCurrentMenuBarItems()
	{
		// Use a map for merging the MenuItemGroups from the varying app states.
		std::map<string, std::vector<MenuItem>> menuItems;
		
		// Merge from bottom of stack to top of stack.
		for (auto it = m_StateStack.begin(); it != m_StateStack.end(); it++)
		{
			// Retrieve the menu items for the state. 
			std::unique_ptr<AppState>& appState = *it;

			std::map<string, std::vector<MenuItem>> stateMenuItems = appState->GetMenuBarItems();

			// Merge into the menu item groups of all states.
			for (const auto& keyval : stateMenuItems)
			{
				// Group does not yet exist.
				if (menuItems.find(keyval.first) == menuItems.end())
				{
					menuItems[keyval.first] = std::vector<MenuItem>();
				}

				
				// Add items to the group.
				std::copy(keyval.second.begin(), keyval.second.end(), std::back_inserter(menuItems[keyval.first]));
			}
		}

		return menuItems;
	}
	

	void app::AppStateMachine::HandleInput(float64 dt, core::Window& window)
	{
		// Propagate user input from top of the stack to the end.
		for (int32 i = 0; i < m_StateStack.size(); i++)
		{
			std::unique_ptr<AppState>& appState = m_StateStack[i];
			if (appState->HandleInput(dt, window))
			{
				break;
			}
		}
	}

	void app::AppStateMachine::Tick(float64 dt, core::Window& window)
	{
		// Handle state logic from top of the stack. 
		for (int32 i = 0; i < m_StateStack.size(); i++)
		{
			std::unique_ptr<AppState>& appState = m_StateStack[i];
			appState->Tick(dt, window);
		}
	}

	void app::AppStateMachine::Draw(float64 dt, core::Window& window)
	{
		// Handle drawing logic from bottom of the stack. 
		for (int32 i = m_StateStack.size() - 1; i >= 0; i--)
		{
			std::unique_ptr<AppState>& appState = m_StateStack[i];
			appState->Draw(dt, window);
		}
	}

	void app::AppStateMachine::Gui(float64 dt, core::Window& window)
	{
		// Handle drawing logic from bottom of the stack. 
		for (int32 i = m_StateStack.size() - 1; i >= 0; i--)
		{
			std::unique_ptr<AppState>& appState = m_StateStack[i];
			appState->Gui(dt, window);
		}
	}

}; // End of namespace app.