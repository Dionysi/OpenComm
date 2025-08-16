#pragma once
#include <vector>
#include "AppState.h"
#include "core/error/Assert.h"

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
		* Retrieves the menu bar items for the current application states.
		* Merges any groups that have the same group label.
		*/
		std::map<string, std::vector<MenuItem>> GetCurrentMenuBarItems();

		/*
		* Calls the input method for the active states.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void HandleInput(float64 dt, core::Window& window);
		/*
		* Calls the tick function for the active states.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Tick(float64 dt, core::Window& window);
		/*
		* Calls the drawing logic for the active states.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Draw(float64 dt, core::Window& window);
		/*
		* Calls the gui rendering logic for each of the states.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Gui(float64 dt, core::Window& window);

	private:

		/*
		* Stack containing the application states.
		*/
		std::vector<std::unique_ptr<AppState>> m_StateStack; 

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

}; // End of namespace app.



