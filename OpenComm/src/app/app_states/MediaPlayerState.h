#pragma once
#include "AppState.h"

#include <vector>
#include <fmod/fmod.hpp>

#include "app/media/VideoPlayer.h"
#include "app/gui/media/MediaControlsGui.h"

namespace app 
{

	class MediaPlayerState : public AppState 
	{

	public:

		/*
		* Initializes the app state with the corresponding menu-items.
		*/
		MediaPlayerState(std::vector<MenuItemGroup> menuItems, FMOD::System* fmodSystem, core::Window& window);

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

		
		/*
		* Add a video player to the video player state.
		*/
		void AddMediaPlayer(std::unique_ptr<MediaPlayer> mediaPlayer);
		/*
		* Remove a media player from the playing state.
		* @returns				The unique ptr to the player.
		*/
		std::unique_ptr<MediaPlayer> RemoveMediaPlayer(uint32 playerID);

		/*
		* Enable the gui for the video player.
		* @param[in] player				Pointer to the media player.
		*/
		void EnableVideoPlayerGui(uint32 playerID);
		/*
		* Disable the gui for the video player.
		* @param[in] player				Pointer to the media player.
		*/
		void DisableVideoPlayerGui(uint32 playerID);



		/*
		* Pause all media players.
		*/
		void Pause();
		/*
		* Unpause all media players.
		*/
		void Play();
		/*
		* Retrieve the global paused state for all media players.
		*/
		bool GetPaused();

		/*
		* Seek in all media players.
		*/
		void Seek(uint64 pts);
		/*
		* Seek the next frame.
		*/
		void SeekNextFrame();
		/*
		* Seek to the previous frame.
		*/
		void SeekPreviousFrame();

	private:

		/*
		* Stores a list of active media players.
		*/
		std::map<uint32, std::unique_ptr<MediaPlayer>> m_MediaPlayers;

		struct MediaPlayerDisplayData
		{
			/*
			* Indicates if the video should be displayed in the 
			* GUI. Value is ignored for audio players.
			*/
			bool displayVideo;
		};
		/*
		* Stores the media player display data for each of the media players.
		*/
		std::map<uint32, MediaPlayerDisplayData> m_MediaPlayerDisplayData;
		/*
		* Indicates if the next time that the Video gui is being rendered,
		* the grid-layout should be reconstructed. For example when a 
		* video player is being enabled/disabled or when the gui in its
		* entirety gets toggled.
		*/
		bool m_RecreateVideoGuiLayout = true;
		
		/*
		* Store a reference to the FMOD system for playing sounds.
		*/
		FMOD::System* m_FmodSystem = nullptr;


		/*
		* Floating point presentation time.
		*/
		float64 m_fPresentationTime = 0;
		/*
		* Global paused-state for all media players.
		*/
		bool m_Paused = true;

		/*
		* Parameters to be passed to the media controls gui constructor.
		*/
		ImGuiEx::MediaControlsParams m_MediaControlsParams; 

		/*
		* Select a video file from disk and load into the application.
		*/
		void LoadVideoFromDisk();
		/*
		* Select an audio file from disk and load into the application.
		*/
		void LoadAudioFromDisk();

		/*
		* Construct the GUI for displaying the video feeds of the media players.
		*/
		void VideoPlayerGui();
		/*
		* Render a simple timeline scrubber with basic media controls.
		* Includes a timeline scrubber, play/pause, previous/next frame.
		*/
		void MediaControlsGui(core::InputHandler& input, float32 contentScaleY);


		/*
		* Calculate the frame offset for skipping a frame from the lowest FPS video player.
		*/
		uint64 LowestFrameOffset();
	};

}; // End of namespace app.