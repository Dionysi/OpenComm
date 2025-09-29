#pragma once
#include "types.h"
#include "AppState.h"
#include "MediaPlayerState.h"
#include "core/window/Window.h"
#include "app/gui/overlays/TextInputOverlay.h"

#include "app/project/OCMProject.h"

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
		DefaultState();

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
		bool HandleInput(float64 dt) override;
		/*
		* State application logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Tick(float64 dt) override;
		/*
		* State generic drawing logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Draw(float64 dt) override;
		/*
		* State graphical user interface drawing logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Gui(float64 dt) override;


	private:

		/*
		* Parameters required for displaying the popup for setting the 
		* required data for creating a new project.
		*/
		bool m_DisplayCreateProjectOverlay = false;

		/*
		* Indicates that we should try to load a project from
		* disk on the next Tick().
		*/
		bool m_LoadProjectFromDisk = false;

		/*
		* Retrieve the MediaPlayerState from the AppStateMachine.
		* Creates the MediaPlayerState if it does not yet exist.
		*/
		MediaPlayerState* GetOrCreateMediaPlayerState();

		/*
		* Loads media from disk and creates a corresponding media player.
		*/
		void LoadMediaPlayer();
		/*
		* Removes all media players from the media player state.
		*/
		void ClearMediaPlayers();
		
		/*
		* Creates a new project. For each previously loaded media,
		* an actor is constructed accordingly.
		* @param[in] projectName			The name for the project.
		*/
		void CreateNewProject(string projectName);
		/*
		* Load a project from disk.
		*/
		void LoadProject();

	}; // End of class DefaultState.

}; // End of namespace app.