#pragma once
#include "AppState.h"
#include <fmod/fmod.hpp>
#include "app/media/VideoPlayer.h"

namespace app
{
	// Data required when the OnDisable function is called for the DefaultAppState.
	struct DefaultAppStateOnDisableData
	{
		core::Window& window;
	};

	class DefaultAppState : public AppState
	{

	private:
		std::unique_ptr<MediaPlayer> m_MediaPlayer;

		/*
		* Floating point presentation time.
		*/
		float64 m_fPresentationTime = 0;

		/*
		* Indicates whether we should rebuild the video player grid.
		* Typically on the first frame or when the window resizes.
		*/
		bool m_RebuildVideoPlayerGrid = false;

	public:

		/*
		* Initializes the app state with the corresponding menu-items.
		*/
		DefaultAppState(std::vector<MenuItemGroup> menuItems, FMOD::System& fmodSystem, core::Window& window);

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

	}; // End of class DefaultAppState.

}; // End of namespace app.