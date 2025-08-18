#pragma once
#include "types.h"
#include "AppState.h"
#include "MediaPlayerState.h"
#include "core/window/Window.h"
#include "app/gui/overlays/CreateProjectOverlayGui.h"

#include "app/project/Project.h"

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
		DefaultState(AppStateMachine& stateMachine, core::Window& window);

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
		* Whenever a MediaPlayer is added to the application,
		* an ActorCreationData structure is added to this list. 
		* These data are then used whenever the user decides to 
		* create a new project.
		* The key value corresponds to the unique media player
		* id. Whenever a media player is removed from the 
		* application, the corresponding actor data is removed 
		* as well.
		*/
		std::map<uint32, ActorCreateData> m_ActorCreationData;

		/*
		* Used for constructing the MediaPlayerState whenever required.
		*/
		core::Window* m_Window = nullptr;

		/*
		* Parameters required for displaying the popup for setting the 
		* required data for creating a new project.
		*/
		ImGuiEx::CreateProjectOverlayParams m_CreateProjectOverlayParams;


		/*
		* Retrieve the MediaPlayerState from the AppStateMachine.
		* Creates the MediaPlayerState if it does not yet exist.
		*/
		MediaPlayerState* GetOrCreateMediaPlayerState(AppStateMachine& stateMachine);

		/*
		* Select a video file from disk and load into the application.
		*/
		void LoadVideo(AppStateMachine& stateMachine);
		/*
		* Select an audio file from disk and load into the application.
		*/
		void LoadAudio(AppStateMachine& stateMachine);

		/*
		* Creates a new project. For each previously loaded media,
		* an actor is constructed accordingly.
		* @param[in] projectName			The name for the project.
		*/
		void CreateNewProject(string projectName, core::Window& window, AppStateMachine& stateMachine);
		/*
		* Load a project from disk.
		*/
		void LoadProject(core::Window& window, AppStateMachine& stateMachine);

	}; // End of class DefaultState.

}; // End of namespace app.