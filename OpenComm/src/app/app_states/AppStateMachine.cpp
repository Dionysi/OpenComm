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
		core::Debug::Log("[PushState] %s", typeid(*state).name());

		m_StateStack.push_back(std::move(state));
		m_StateStack.back()->OnEnable(usrPtr);
	}

	void AppStateMachine::PopState(void* usrPtr)
	{
		core::Debug::Log("[PopState] %s", typeid(*m_StateStack.back()).name());

		m_StateStack.back()->OnDisable(usrPtr);
		m_StateStack.pop_back();
	}

	void AppStateMachine::ReplaceTop(std::unique_ptr<AppState> state, void* usrPtrOld, void* usrPtrNew)
	{
		core::Debug::Log("[ReplaceTop] %s --> %s", typeid(*m_StateStack.back()).name(), typeid(*state).name());

		// Pop the previous state from the stack.
		PopState(usrPtrOld);
		// Push the new state on top of the stack.
		PushState(std::move(state), usrPtrNew);
	}

	void AppStateMachine::ReplaceStack(std::unique_ptr<AppState> state, void* usrPtrOld, void* usrPtrNew)
	{
		core::Debug::Log("[ReplaceStack] %s", typeid(*state).name());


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

	std::map<string, MenuItemGroup> AppStateMachine::GetCurrentMenuBarItems()
	{
		// Use a map for merging the MenuItemGroups from the varying app states.
		std::map<string, MenuItemGroup> menuItems;
		
		// Merge from bottom of stack to top of stack.
		for (auto it = m_StateStack.begin(); it != m_StateStack.end(); it++)
		{
			// Retrieve the menu items for the state. 
			std::unique_ptr<AppState>& appState = *it;

			std::map<string, MenuItemGroup> stateMenuItems = appState->GetMenuBarItems();

			// Merge into the menu item groups of all states.
			for (const auto& keyval : stateMenuItems)
			{
				// Group does not yet exist.
				if (menuItems.find(keyval.first) == menuItems.end())
				{
					menuItems[keyval.first] = keyval.second;
				}
				else
				{
					menuItems[keyval.first].priority = std::max(menuItems[keyval.first].priority, keyval.second.priority);
					// Add items to the group.
					std::copy(keyval.second.menuItems.begin(), keyval.second.menuItems.end(), 
						std::back_inserter(menuItems[keyval.first].menuItems));
				}
			}
		}

		return menuItems;
	}

	bool AppStateMachine::MenuBarItemExists(const string& groupLabel, const MenuItem& item)
	{
		std::map<string, MenuItemGroup> groups = GetCurrentMenuBarItems();

		// Check if the group exists.
		if (groups.find(groupLabel) == groups.end())
		{
			// Group does not exist.
			return false;
		}
		
		// Check if item exists in group.
		MenuItemGroup group = groups[groupLabel];
		
		if (std::find_if(group.menuItems.begin(), group.menuItems.end(), [&](MenuItem& other)
			{
				return other.label == item.label;
			}) == group.menuItems.end())
		{
			// Item not found in group.
			return false;
		}

		// Item found in group.
		return true;
	}
	

	void AppStateMachine::HandleInput(float64 dt)
	{
		// Claim synchronization primitive for background threads. 
		m_BgThreadSyncMtx.lock();
		
		// Reset the tick for the appstate.
		AppState::ResetTick();

		// Propagate user input from top of the stack to the end.
		for (int32 i = 0; i < m_StateStack.size(); i++)
		{
			std::unique_ptr<AppState>& appState = m_StateStack[i];
			if (appState->HandleInput(dt))
			{
				break;
			}
		}
	}

	void AppStateMachine::Tick(float64 dt)
	{
		// Handle state logic from top of the stack. 
		for (int32 i = 0; i < m_StateStack.size(); i++)
		{
			std::unique_ptr<AppState>& appState = m_StateStack[i];
			appState->Tick(dt);
		}
	}

	void AppStateMachine::Draw(float64 dt)
	{
		// Handle drawing logic from bottom of the stack. 
		for (int32 i = m_StateStack.size() - 1; i >= 0; i--)
		{
			std::unique_ptr<AppState>& appState = m_StateStack[i];
			appState->Draw(dt);
		}
	}

	void AppStateMachine::Gui(float64 dt)
	{
		// Handle drawing logic from bottom of the stack. 
		for (int32 i = m_StateStack.size() - 1; i >= 0; i--)
		{
			std::unique_ptr<AppState>& appState = m_StateStack[i];

			if (!appState) break;

			appState->Gui(dt);
		}

		// Gui is always called last for the tick-functions. 
		// Unlock mutex and allow background threads to synchronize their state.
		m_BgThreadSyncMtx.unlock();

	}


	void AppStateMachine::AcquireBgSyncMutex()
	{
		m_BgThreadSyncMtx.lock();
	}

	void AppStateMachine::ReleaseBgSyncMutex()
	{
		m_BgThreadSyncMtx.unlock();
	}

}; // End of namespace app.