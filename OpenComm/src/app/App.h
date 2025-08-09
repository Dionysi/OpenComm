#pragma once
#include "types.h"
#include <fmod/fmod.hpp>
#include <vector>

#include "core/window/Window.h"
#include "app/app_states/AppStateMachine.h"

namespace app
{
	class App
	{

	public:
		App(core::Window& window, FMOD::System& fmodSystem);
		~App();

		/*
		* Calls the input method for the FSM.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void HandleInput(float64 dt, core::Window& window);
		/*
		* Calls the tick function for the FSM.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Tick(float64 dt, core::Window& window);
		/*
		* Calls the drawing logic for the FSM.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Draw(float64 dt, core::Window& window);
		/*
		* Calls the gui rendering logic for the FSM.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Gui(float64 dt, core::Window& window);

	private:

		/*
		* FSM for maintaining the application state.
		*/
		std::unique_ptr<AppStateMachine> m_AppFSM;

		/*
		* Create the main docking window for rendering the gui. 
		* @param[in] window			Window that is used for rendering the application.
		*/
		void GuiDockingWindow(core::Window& window);


	}; // End of class Editor.

}; // End of namespace app.


