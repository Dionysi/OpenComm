#include "MediaPlayerState.h"
#include "app/utilities/FileDialogUtils.h"
#include "app/gui/videoplayer/VideoPlayerGui.h"

namespace app
{
	MediaPlayerState::MediaPlayerState(std::vector<MenuItemGroup> menuItems, FMOD::System* fmodSystem, core::Window& window)
		: AppState(menuItems)
	{
		m_FmodSystem = fmodSystem;

		MenuItemGroup fileGroup
		{
			"\xef\x85\x9b File",
			{}
		};

		MenuItem exit
		{
			"\xef\x80\x91 Exit",
			true,
			[&]() { window.SignalClose(); },
			core::KeyCombo
			{
				{
					core::Key::LeftControl,
					core::KeyState::Down
				},
				{
					core::Key::W,
					core::KeyState::Pressed
				}
			}
		};

		MenuItem loadVideo
		{
			"\xef\x81\xa7 Load video",
			true,
			[&]()
			{
				LoadVideoFromDisk();
			},
			core::KeyCombo
			{
				{
					core::Key::LeftControl,
					core::KeyState::Down
				},
				{
					core::Key::N,
					core::KeyState::Down
				},
				{
					core::Key::V,
					core::KeyState::Pressed
				}
			}
		};

		MenuItem loadAudio
		{
			"\xef\x81\xa7 Load audio",
			true,
			[&]()
			{
				LoadAudioFromDisk();
			},
			core::KeyCombo
			{
				{
					core::Key::LeftControl,
					core::KeyState::Down
				},
				{
					core::Key::N,
					core::KeyState::Down
				},
				{
					core::Key::A,
					core::KeyState::Pressed
				}
			}
		};

		fileGroup.items.push_back(exit);
		fileGroup.items.push_back(loadVideo);
		fileGroup.items.push_back(loadAudio);

		// Add the items to the menu bar.
		m_MenuBarItems.push_back(fileGroup);



		// Register to the window resize callback to notify the GUI to recreate the video player layout.
		window.RegisterWindowResizeCallback
		(
			this,
			[&](void* ptr, int32 width, int32 height)
			{
				m_RecreateVideoGuiLayout = true;
			}
		);
	}


	void MediaPlayerState::OnEnable(void* usrPtr)
	{

	}

	void MediaPlayerState::OnDisable(void* usrPtr)
	{

	}


	bool MediaPlayerState::HandleInput(float64 dt, core::Window& window)
	{
		// Call base input for handling menu item shortcuts.
		AppState::HandleInput(dt, window);

		core::InputHandler& input = window.GetInputHandler();

		// Play/Pause
		if (input.KeyPressed(core::Key::Space))
		{
			if (m_Paused)
			{
				for (std::unique_ptr<MediaPlayer>& mediaPlayer : m_MediaPlayers)
				{
					mediaPlayer->Play();
					m_Paused = false;
				}
			}
			else
			{
				for (std::unique_ptr<MediaPlayer>& mediaPlayer : m_MediaPlayers)
				{
					mediaPlayer->Pause();
					m_Paused = true;
				}
			}
		}

		// Restart media.
		if (input.KeyPressed(core::Key::R))
		{
			for (std::unique_ptr<MediaPlayer>& mediaPlayer : m_MediaPlayers)
			{
				mediaPlayer->Seek(0);
			}
			m_fPresentationTime = 0.0;
		}

		return false;
	}

	void MediaPlayerState::Tick(float64 dt, core::Window& window)
	{
		if (!m_Paused)
		{
			// Increment the presentation time (convert to ms).
			m_fPresentationTime += dt * 1000.0;
		}
	}

	void MediaPlayerState::Draw(float64 dt, core::Window& window)
	{
		if (m_Paused) return;

		for (std::unique_ptr<MediaPlayer>& mediaPlayer : m_MediaPlayers)
		{
			mediaPlayer->Update((int64)m_fPresentationTime);
		}
	}

	void MediaPlayerState::Gui(float64 dt, core::Window& window)
	{

		// Extract the video players from the media players.
		std::vector<VideoPlayer*> videoPlayers;

		for (std::unique_ptr<MediaPlayer>& mediaPlayer : m_MediaPlayers)
		{
			VideoPlayer* videoPlayer = dynamic_cast<VideoPlayer*>(mediaPlayer.get());

			// MediaPlayer is not video player.
			if (!videoPlayer) continue;

			// Check if the video player should be displayed.
			if (!m_MediaPlayerDisplayData[mediaPlayer.get()].displayVideo) continue;

			// Add video player for GUI display.
			videoPlayers.push_back(videoPlayer);
		}

		// Display video's in GUI.
		if (ImGuiEx::CreateVideoDockWindow(videoPlayers.size(), m_RecreateVideoGuiLayout))
		{
			for (VideoPlayer*& player : videoPlayers)
			{
				if (ImGuiEx::BeginVideoPlayerFrameGui(player->GetVideoFrameData()))
				{


					ImGuiEx::EndVideoPlayerFrameGui();
				}
			}

			m_RecreateVideoGuiLayout = false;
		}

	}


	void MediaPlayerState::AddMediaPlayer(std::unique_ptr<MediaPlayer> mediaPlayer)
	{
		// Setup display data.
		m_MediaPlayerDisplayData[mediaPlayer.get()] = { true };
		m_RecreateVideoGuiLayout = true;

		// Add to media players.
		m_MediaPlayers.push_back(std::move(mediaPlayer));

		// Seek to current PTS.
		m_MediaPlayers.back()->Seek((int64)m_fPresentationTime);
		m_Paused ? m_MediaPlayers.back()->Pause() : m_MediaPlayers.back()->Play();
	}

	void MediaPlayerState::EnableVideoPlayerGui(MediaPlayer* player)
	{
		m_MediaPlayerDisplayData[player].displayVideo = true;
		m_RecreateVideoGuiLayout = true;
	}

	void MediaPlayerState::DisableVideoPlayerGui(MediaPlayer* player)
	{
		m_MediaPlayerDisplayData[player].displayVideo = false;
		m_RecreateVideoGuiLayout = true;
	}


	void MediaPlayerState::Pause()
	{
		for (std::unique_ptr<MediaPlayer>& player : m_MediaPlayers)
		{
			player->Pause();
		}
	}

	void MediaPlayerState::Play()
	{
		for (std::unique_ptr<MediaPlayer>& player : m_MediaPlayers)
		{
			player->Play();
		}
	}

	bool MediaPlayerState::GetPaused()
	{
		return m_Paused;
	}

	void MediaPlayerState::LoadVideoFromDisk()
	{
		string path;
		if (!FileDialogUtils::SelectSingleFileDialog(path, "Select file", { "*.mp4", "*.mkv" })) return;

		for (int32 i = 0; i < 4; i++)
		{
			std::unique_ptr<VideoPlayer> mediaPlayer = std::make_unique<VideoPlayer>(path, *m_FmodSystem);
			AddMediaPlayer(std::move(mediaPlayer));
		}
	}

	void MediaPlayerState::LoadAudioFromDisk()
	{
		string path;
		if (!FileDialogUtils::SelectSingleFileDialog(path, "Select file", { "*.mp3", "*.wav" })) return;

		std::unique_ptr<AudioPlayer> mediaPlayer = std::make_unique<AudioPlayer>(path, *m_FmodSystem);

		AddMediaPlayer(std::move(mediaPlayer));
	}

}; // End of namespace app.