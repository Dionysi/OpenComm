#pragma once
#include "AppState.h"

#include <vector>
#include <fmod/fmod.hpp>

#include "app/media/VideoPlayer.h"
#include "app/gui/media/MediaControlsGui.h"
#include "app/utilities/IteratorUtils.h"

namespace app 
{

	class MediaPlayerState : public AppState 
	{

	public:

		/*
		* Initializes the app state with the corresponding menu-items.
		*/
		MediaPlayerState();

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
		* Retrieve a media player based on their unique id. 
		* @param[in] playerID				The unique ID of the desired media player.
		* @returns							Pointer to the media player with ID or nullptr if it does not exist.
		*/
		MediaPlayer* GetMediaPlayer(uint32 playerID);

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
		* Retrieve the current presentation timestamp in ms.
		*/
		uint64 pts();
		/*
		* Set the presentation time without seeking. Automatically 
		* pauses the media player. This function is used by GUIs
		* that scrub the pts, but do not want to immediately seek
		* to the pts while scrubbing.
		* @param[in] pts			New pts. 
		*/
		void SetPtsNoSeek(uint64 pts);

		/*
		* Mutes all media players.
		*/
		void MuteAll();
		/*
		* Unmutes all media players.
		*/
		void UnMuteAll();
		/*
		* Mutes a specific media player.
		*/
		void MutePlayer(uint32 playerID);
		/*
		* Unmutes a specific media player.
		*/
		void UnMutePlayer(uint32 playerID);
		/*
		* Retrieve the muted state of a media player.
		* @returns				True if the media player is muted OR if the media player does not exist. 
		*/
		bool muted(uint32 playerID);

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
		bool paused();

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

		/*
		* Register a callback function for when a media player is removed
		* from the state.
		* @param[in] ptr			Pointer used to identify the callback. Typically
		*							a pointer to the object registering the callback.
		*							Used for removing the callback.
		* @param[in] callback		Callback function that is called whenever a 
		*							media player is removed from the app state.
		*							The unique media player id is passed as parameter.
		*/
		void AddOnMediaPlayerRemovedCallback(void* ptr, std::function<void(uint32)> callback);
		/*
		* Deregisters the callback function for when a media player
		* is removed from the app state for the given pointer.
		* @param[in] ptr			The pointer that was used to register
		*							the callback function initially.
		*/
		void RemoveOnMediaPlayerRemovedCallback(void* ptr);



		ConstMapKeyRange<uint32, std::unique_ptr<MediaPlayer>>			MediaPlayerIDs() const;

		MapUniquePtrRange<uint32, MediaPlayer>							MediaPlayers();
		ConstMapUniquePtrRange<uint32, MediaPlayer>						MediaPlayers() const;


	private:

		/*
		* Stores the callback functions for whenever a media player is removed from the app state.
		*/
		std::map<void*, std::function<void(uint32)>> m_OnMediaPlayerRemovedCallbacks;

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
		* Floating point presentation time.
		*/
		float64 m_fPresentationTime = 0;
		/*
		* Global paused-state for all media players.
		*/
		bool m_Paused = true;

		/*
		* Indiates whether we should display the GUI for the video player.
		*/
		bool m_DisplayVideoPlayer = true;

		/*
		* Parameters to be passed to the media controls gui constructor.
		*/
		ImGuiEx::MediaControlsParams m_MediaControlsParams; 

		/*
		* Construct the GUI for displaying the video feeds of the media players.
		*/
		void VideoPlayerGui();
		/*
		* Render a simple timeline scrubber with basic media controls.
		* Includes a timeline scrubber, play/pause, previous/next frame.
		*/
		void MediaControlsGui(float32 contentScaleY);


		/*
		* Calculate the frame offset for skipping a frame from the lowest FPS video player.
		*/
		uint64 LowestFrameOffset();
	};

}; // End of namespace app.