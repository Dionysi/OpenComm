#pragma once
#include "AppState.h"

#include <vector>

#include "app/media/MediaPlayer.h"
#include "app/media/AudioData.h"
#include "app/media/FrameDisplayData.h"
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
		*/
		void RemoveMediaPlayer(uint32 playerID);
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
		int64 GetPts();
		/*
		* Retrieve minimum pts for media.
		*/
		int64 MinPts();
		/*
		* Retrieve maximum pts for media.
		*/
		int64 MaxPts();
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
		* Retrieve the GetMuted state of a media player.
		* @param[out] GetMuted				True if the media player is GetMuted.
		* @returns						True if the media player exists. False otherwise.
		*/
		bool GetMuted(uint32 playerID, bool& muted);
		/*
		* Check if all media players are currently GetMuted.
		* @returns				True if all players are currently GetMuted.
		*						False if any player is unmuted.
		*/
		bool GetAllMuted();

		/*
		* Pause all media players.
		*/
		void Pause();
		/*
		* Unpause all media players.
		*/
		void Play();
		/*
		* Retrieve the global GetPaused state for all media players.
		*/
		bool GetPaused();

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
		bool GetPlaybackOffset(uint32 playerID, int64& offset);
		/*
		* Retrieve the duration of the media in milliseconds.
		* @param[in] playerID			The media player id.
		* @param[out] duration			Duration in milliseconds.
		* @returns						True if the media player exists. False otherwise.
		*/
		bool GetDuration(uint32 playerID, int64& duration);


		/*
		* Sets the GetVolume for a player.
		* @param[in] playerID				Media player id.
		* @param[in] GetVolume					Volume for the media player. This GetVolume is scaled by the master GetVolume.
		*/
		void SetPlayerVolume(uint32 playerID, float32 volume);
		/*
		* Retrieve the GetVolume for a media player.
		* @param[in] playerID				Media player id.
		* @param[out] GetVolume				Volume for the media player.
		* @returns							True if the media player exists. False otherwise.
		*/
		bool GetVolume(uint32 playerID, float32& volume);

		/*
		* Set the master GetVolume for the media player state. Each media player's
		* GetVolume level is scaled by this value.
		* @param[in] GetVolume					1.0 is default.
		*/
		void SetMasterVolume(float32 volume);
		/*
		* Retrieve the master GetVolume level.
		*/
		float32 GetMasterVolume();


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
		bool HasVideoPlayer(uint32 playerID);
		/*
		* Check if the media player for the given ID is an audio player.
		* @returns					True if audio player. False if does not exists or not audio player.
		*/
		bool HasAudioPlayer(uint32 playerID);

		/*
		* Retrieve the audio data for a media player.
		*/
		bool GetAudioData(uint32 playerID, AudioData& audioData);
		/*
		* Retrieve the video player data for a media player.
		*/
		bool GetFrameDisplayData(uint32 playerID, FrameDisplayData& videoData);
		/*
		* Retrieve the media path for a media player.
		*/
		bool GetMediaPath(uint32 playerID, string& path);


		ConstMapKeyRange<uint32, std::unique_ptr<MediaPlayer>>	MediaPlayerIDs() const;


	protected:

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
		* Global GetPaused-state for all media players.
		*/
		bool m_Paused = true;

		/*
		* Indiates whether we should display the GUI for the video player.
		*/
		bool m_DisplayVideoPlayer = true;

		/*
		* Master GetVolume scales the GetVolume of each media player.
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


		// Iterators over media players.
		MapUniquePtrRange<uint32, MediaPlayer>							MediaPlayers();
		ConstMapUniquePtrRange<uint32, MediaPlayer>						MediaPlayers() const;

	};

}; // End of namespace app.