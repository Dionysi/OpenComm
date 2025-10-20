#pragma once
#include <mutex>
#include <vector>

#include "states/AppState.h"
#include "core/error/Assert.h"
#include "core/debug/Log.h"

namespace app
{

	class AppStateMachine
	{

	public:

		/*
		* Creates empty state machine.
		*/
		AppStateMachine();
		/*
		* Initialize the AppFSM with an initial state.
		* @param[in] state						Initial app state.
		* @param[in, optional] usrPtr			Optional state-specific data.
		*/
		AppStateMachine(std::unique_ptr<AppState> state, void* usrPtr = nullptr);
		/*
		* Pops all states from the stack calling their OnDisable functions without any user data.
		*/
		~AppStateMachine();

		/*
		* Pushes a state to the top of the state stack.
		* @param[in] state						The new state that is to be pushed on top of the stack.
		* @param[in, optional] usrPtr			Optional user-defined data passed to the OnEnable function.
		*/
		void PushState(std::unique_ptr<AppState> state, void* usrPtr = nullptr);
		/*
		* Pops the state at the top of the stack. Throws an exception if the stack contains only a single state.
		* @param[in, optional] usrPtr			Optional user-defined data passed to the OnEnable function.
		*/
		void PopState(void* usrPtr = nullptr);

		/*
		* Replaces the top of the stack with the given state.
		* @param[in] state						State to replace the top of the stack.
		* @param[in, optional] usrPtrOld		Optional data passed to the OnDisable of the old state.
		* @param[in, optional] usrPtrNew		Optional data passed to the OnEnable of the new state.
		*/
		void ReplaceTop(std::unique_ptr<AppState> state, void* usrPtrOld = nullptr, void* usrPtrNew = nullptr);
		/*
		* Replaces the full stack by the new state.
		* @param[in] state						State to replace the top of the stack.
		* @param[in, optional] usrPtrOld		Optional data passed to the OnDisable of the old states.
		* @param[in, optional] usrPtrNew		Optional data passed to the OnEnable of the new state.
		*/
		void ReplaceStack(std::unique_ptr<AppState> state, void* usrPtrOld = nullptr, void* usrPtrNew = nullptr);

		/*
		* Retrieves the state at the top of the stack.
		*/
		AppState* GetCurrentState();

		/*
		* Search for AppState of type T. Returns pointer to the first state of
		* type T found. NULL if not found.
		*/
		template<typename T>
		T* FindState();
		/*
		* Search for AppState of type T. Returns a list of pointers
		* to all states of type t.
		*/
		template<typename T>
		std::vector<T*> FindAllStates();

		/*
		* Find the state of type T and replace it in the stack with the new state.
		* When there is no state of type T in the stack, the new state gets pushed
		* to the top of the stack.
		* @param[in] state								New state to replace the old state of type T with.
		* @param[in, optional] usrPtrOld				Passed to the old state's OnDisable function.
		* @param[in, optional] usrPtrNew				Passed to the new state's OnEnable function.
		* @returns										Unique ptr to the old state that was removed. Nullptr
		*												if no state of type t.
		*/
		template<typename T>
		std::unique_ptr<AppState> SwapState(std::unique_ptr<AppState> state, void* usrPtrOld = nullptr, void* usrPtrNew = nullptr);

		/*
		* Removes state of type T from the stack. If state exists, it is returned.
		*/
		template<typename T>
		std::unique_ptr<AppState> RemoveState(void* usrPtr = nullptr);

		/*
		* Retrieves the menu bar items for the current application states.
		* Merges any groups that have the same group label.
		*/
		std::map<string, MenuItemGroup> GetCurrentMenuBarItems();
		/*
		* Check if the menu bar item exists in any of the app states.
		*/
		bool MenuBarItemExists(const string& group, const MenuItem& item);

		/*
		* Calls the input method for the active states.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void HandleInput(float64 dt);
		/*
		* Calls the tick function for the active states.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Tick(float64 dt);
		/*
		* Calls the drawing logic for the active states.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Draw(float64 dt);
		/*
		* Calls the gui rendering logic for each of the states.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Gui(float64 dt);


		/*
		* Used for background threads to synchronize their states with the main thread.
		*/
		void AcquireBgSyncMutex();
		/*
		* Releases the synchronization primitive for synchronizing background thread states with the main thread.
		*/
		void ReleaseBgSyncMutex();

	private:

		/*
		* Stack containing the application states.
		*/
		std::vector<std::unique_ptr<AppState>> m_StateStack;

		/*
		* Synchronization primitive used by background threads to synchronize their state.
		*/
		std::mutex m_BgThreadSyncMtx{};

	}; // End of class AppFSM.

	template<typename T>
	inline T* AppStateMachine::FindState()
	{

		for (std::unique_ptr<AppState>& state : m_StateStack)
		{
			T* ptr = dynamic_cast<T*>(state.get());

			if (ptr)
			{
				return ptr;
			}
		}

		return nullptr;
	}

	template<typename T>
	inline std::vector<T*> AppStateMachine::FindAllStates()
	{
		std::vector<T*> states;

		for (std::unique_ptr<AppState>& state : m_StateStack)
		{
			T* ptr = dynamic_cast<T*>(state.get());

			if (ptr)
			{
				states.push_back(ptr);
			}
		}

		return states;
	}

	template<typename T>
	inline std::unique_ptr<AppState> AppStateMachine::SwapState(std::unique_ptr<AppState> state, void* usrPtrOld, void* usrPtrNew)
	{
		if (state)
		{
			core::Debug::Log("[SwapState] %s --> %s", typeid(T).name(), typeid(*state).name());
		}
		else
		{

			core::Debug::Log("[RemoveState] %s", typeid(T).name());
		}

		// Search for state of type T. 
		for (uint32 i = 0; i < m_StateStack.size(); i++)
		{
			T* ptr = dynamic_cast<T*>(m_StateStack[i].get());

			if (ptr)
			{
				// Swap the old state with the new state.
				std::unique_ptr<AppState> oldState = std::move(m_StateStack[i]);
				oldState->OnDisable(usrPtrOld);

				// If new state passed, swap.
				if (state)
				{
					m_StateStack[i] = std::move(state);
					m_StateStack[i]->OnEnable(usrPtrNew);
				}
				// Nullptr, simply erase.
				else
				{
					m_StateStack.erase(m_StateStack.begin() + i);
				}

				// Return the old state.
				return std::move(oldState);
			}
		}


		// No state of type T found. Push new state to the top of the stack.
		if (state) PushState(std::move(state), usrPtrNew);


		return nullptr;
	}

	template<typename T>
	inline std::unique_ptr<AppState> AppStateMachine::RemoveState(void* usrPtr)
	{

		return SwapState<T>(nullptr, usrPtr);
	}

}; // End of namespace app.



