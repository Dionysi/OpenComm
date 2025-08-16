#pragma once
#include "types.h"
#include "AppState.h"
#include "MediaPlayerState.h"
#include "core/window/Window.h"

namespace app
{

	// Forwad declare.
	class AppStateMachine;

	class DefaultState : public AppState
	{

	public:

		/*
		* Initializes the app state with the corresponding menu-items.
		*/
		DefaultState(AppStateMachine* stateMachine, core::Window& window);

		/*
		* Is called when the app switches to the app state.
		* @param[in, optional] usrPtr			State-specific data.
		*/
		void OnEnable(void* usrPtr = nullptr) override;
		/*
		* Is called when the app switches to a different app-state.
		* @param[in, optional] usrPtr			State-specific data.
		*/
		void OnDisable(void* usrPtr = nullptr) override;

		/*
		* Handles user-input for the state.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		* @returns					True if the state should intercept any user input logic for the lower-level states.
		*/
		bool HandleInput(float64 dt, core::Window& window) override;
		/*
		* State application logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Tick(float64 dt, core::Window& window) override;
		/*
		* State generic drawing logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Draw(float64 dt, core::Window& window) override;
		/*
		* State graphical user interface drawing logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Gui(float64 dt, core::Window& window) override;


	private:
		/*
		* Reference to the state machine.
		*/
		AppStateMachine* m_AppStateMachine = nullptr;

		/*
		* Select a video file from disk and load into the application.
		*/
		void LoadVideoFromDisk(MediaPlayerState* mediaPlayerState);
		/*
		* Select an audio file from disk and load into the application.
		*/
		void LoadAudioFromDisk(MediaPlayerState* mediaPlayerState);

	}; // End of class DefaultState.

}; // End of namespace app.