#include "AppStateMachine.h"
#include <map>

namespace app
{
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

	std::vector<MenuItemGroup> AppStateMachine::GetCurrentMenuBarItems()
	{
		// Use a map for merging the MenuItemGroups from the varying app states.
		std::map<string, MenuItemGroup> menuItems{};
		
		// Merge from bottom of stack to top of stack.
		for (auto it = m_StateStack.begin(); it != m_StateStack.end(); ++it)
		{
			// Retrieve the menu items for the state. 
			std::unique_ptr<AppState>& appState = *it;
			std::vector<MenuItemGroup> stateMenuItems = appState->GetMenuBarItems();

			// Merge into the menu item groups of all states.
			for (const MenuItemGroup& group : stateMenuItems)
			{
				// Group does not yet exist.
				if (menuItems.find(group.label) == menuItems.end())
				{
					menuItems[group.label] = group;
				}
				// Group exists, extend items.
				else
				{
					menuItems[group.label].items.insert(
						menuItems[group.label].items.end(),
						group.items.begin(),
						group.items.end()
						);
				}
			}
		}

		// Flatten the map to a vector and return.
		std::vector<MenuItemGroup> result{};
		for (auto& kv : menuItems)
		{
			result.push_back(kv.second);
		}

		return result;

	}
	
	void app::AppStateMachine::HandleInput(float64 dt, core::Window& window)
	{
		// Propagate user input from top of the stack to the end.
		for (auto it = m_StateStack.rbegin(); it != m_StateStack.rend(); ++it)
		{
			std::unique_ptr<AppState>& appState = *it;

			if (appState->HandleInput(dt, window))
			{
				break;
			}
		}
	}

	void app::AppStateMachine::Tick(float64 dt, core::Window& window)
	{
		// Handle state logic from top of the stack. 
		for (auto it = m_StateStack.rbegin(); it != m_StateStack.rend(); ++it)
		{
			std::unique_ptr<AppState>& appState = *it;
			appState->Tick(dt, window);
		}
	}

	void app::AppStateMachine::Draw(float64 dt, core::Window& window)
	{
		// Handle drawing logic from bottom of the stack. 
		for (auto it = m_StateStack.begin(); it != m_StateStack.end(); ++it)
		{
			std::unique_ptr<AppState>& appState = *it;
			appState->Draw(dt, window);
		}
	}

	void app::AppStateMachine::Gui(float64 dt, core::Window& window)
	{
		// Handle drawing logic from bottom of the stack. 
		for (auto it = m_StateStack.begin(); it != m_StateStack.end(); ++it)
		{
			std::unique_ptr<AppState>& appState = *it;
			appState->Gui(dt, window);
		}
	}

}; // End of namespace app.