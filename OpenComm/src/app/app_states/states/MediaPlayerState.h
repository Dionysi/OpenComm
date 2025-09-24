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
		* Check if a media player with the given id exists.
		*/
		bool MediaPlayerExists(uint32 playerID);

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
		int64 pts();
		/*
		* Retrieve minimum pts for media.
		*/
		int64 minPts();
		/*
		* Retrieve maximum pts for media.
		*/
		int64 maxPts();
		/*
		* Set the presentation time without seeking. Automatically 
		* pauses the media player. This function is used by GUIs
		* that scrub the pts, but do not want to immediately seek
		* to the pts while scrubbing.
		* @param[in] pts			New pts. 
		*/
		void SetPtsNoSeek(int64 pts);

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
		* @param[out] muted				True if the media player is muted.
		* @returns						True if the media player exists. False otherwise.
		*/
		bool muted(uint32 playerID, bool& muted);
		/*
		* Check if all media players are currently muted.
		* @returns				True if all players are currently muted.
		*						False if any player is unmuted.
		*/
		bool allMuted();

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
		* Set the playback offset for the media player.
		* @param[in] playerID				Media player identifier.
		* @param[in] offset					Updated playback offset in milliseconds.
		* @param[in, optional] seek			Seek in the media player to the right position.
		*/
		void SetPlaybackOffset(uint32 playerID, int64 offset, bool seek = true);
		/*
		* Retrieve the playback offset of a media player.
		* @param[in] playerID			The media player id.
		* @param[out] offset			Playback offset in milliseconds.
		* @returns						True if the media player exists. False otherwise.
		*/
		bool playbackOffset(uint32 playerID, int64& offset);
		/*
		* Retrieve the duration of the media in milliseconds.
		* @param[in] playerID			The media player id.
		* @param[out] duration			Duration in milliseconds.
		* @returns						True if the media player exists. False otherwise.
		*/
		bool duration(uint32 playerID, int64& duration);

		
		/*
		* Sets the volume for a player.
		* @param[in] playerID				Media player id.
		* @param[in] volume					Volume for the media player. This volume is scaled by the master volume.
		*/
		void SetPlayerVolume(uint32 playerID, float32 volume);
		/*
		* Retrieve the volume for a media player.
		* @param[in] playerID				Media player id.
		* @param[out] volume				Volume for the media player.
		* @returns							True if the media player exists. False otherwise.
		*/
		bool volume(uint32 playerID, float32& volume);

		/*
		* Set the master volume for the media player state. Each media player's
		* volume level is scaled by this value.
		* @param[in] volume					1.0 is default.
		*/
		void SetMasterVolume(float32 volume);
		/*
		* Retrieve the master volume level.
		*/
		float32 masterVolume();


		/*
		* Seek in all media players.
		*/
		void Seek(int64 pts);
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


		/*
		* Check if the media player for the given ID is a video player.
		* @returns					True if video player. False if does not exists or not video player.
		*/
		bool IsVideoPlayer(uint32 playerID);
		/*
		* Check if the media player for the given ID is an audio player.
		* @returns					True if audio player. False if does not exists or not audio player.
		*/
		bool IsAudioPlayer(uint32 playerID);
		
		/*
		* Retrieve the audio data for a media player.
		*/
		bool GetAudioData(uint32 playerID, AudioData& audioData);
		/*
		* Retrieve the video player data for a media player.
		*/
		bool GetVideoPlayerData(uint32 playerID, VideoPlayerData& videoData);

		/*
		* Extract the video thumbnails from the video player.
		*/
		std::vector<Thumbnail> ExtractThumbnails(uint32 playerID, uint32 width, uint32 height, uint64 interval);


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
		* Master volume scales the volume of each media player.
		*/
		float32 m_MasterVolume = 1.0f;

		/*
		* Parameters to be passed to the media controls gui constructor.
		*/
		ImGuiEx::MediaControlsParams m_MediaControlsParams; 

		/*
		* Construct the GUI for displaying the video feeds of the media players.
		*/
		void VideoPlayerGui();

		/*
		* Retrieve a media player based on their unique id.
		* @param[in] playerID				The unique ID of the desired media player.
		* @returns							Pointer to the media player with ID or nullptr if it does not exist.
		*/
		MediaPlayer* GetMediaPlayer(uint32 playerID);

		/*
		* Calculate the frame offset for skipping a frame from the lowest FPS video player.
		*/
		int64 LowestFrameOffset();

		/*
		* Resets the media player gui params.
		*/
		void ResetMediaPlayerGuiParams();
	};

}; // End of namespace app.