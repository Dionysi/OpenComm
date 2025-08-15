#include "MediaPlayerState.h"
#include "app/utilities/FileDialogUtils.h"
#include "app/gui/media/VideoPlayerGui.h"
#include "app/utilities/PTSFormatUtils.h"

#include <IconFontCppHeaders/IconsFontAwesome5.h>
#include <ImGui/imgui_internal.h>
#include <core/debug/Log.h>

namespace app
{
	MediaPlayerState::MediaPlayerState(std::vector<MenuItemGroup> menuItems, FMOD::System* fmodSystem, core::Window& window)
		: AppState(menuItems)
	{
		m_FmodSystem = fmodSystem;

		MenuItemGroup viewGroup
		{
			"\xef\x81\xae View",
			{ }
		};

		MenuItem toggleVideo
		{
			"\xef\x80\x91 Toggle Video",
			&s_MenuItemEnabled,
			nullptr,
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

		MenuItemGroup fileGroup
		{
			"\xef\x85\x9b File",
			{}
		};

		MenuItem exit
		{
			"\xef\x80\x91 Exit",
			&s_MenuItemEnabled,
			nullptr,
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
			&s_MenuItemEnabled,
			nullptr,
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
			&s_MenuItemEnabled,
			nullptr,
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
		m_MenuBarItems.push_back(viewGroup);
		m_MenuBarItems.push_back(fileGroup);

		m_MediaControlsParams =
		{
			m_Paused,										// paused
			(uint64)m_fPresentationTime,					// pts
			0,												// minPts
			0,												// maxPts
			true,											// controlsDisabled
			[&]()											// OnPlayPause
			{
				m_Paused ? Play() : Pause();
			},
			[&]()											// OnNextFrame
			{
				SeekNextFrame();
			},
			[&]()											// OnPreviousFrame
			{
				SeekPreviousFrame();
			},
			[&](uint64 pts)									// OnScrubbingStart
			{
				// Try to claim the right to interaction.
				if (!s_InteractionBarrier.TryClaim(this))
				{
					return false;
				}

				// Do nothing if pts did not change.
				if (pts != m_MediaControlsParams.pts)
				{
					// Seek to new pts.
					Seek(pts);
				}

				return true;
			},
			[&](uint64 pts)									// OnScrubberDrag
			{
				// Do nothing if pts did not change.
				if (pts == m_MediaControlsParams.pts)
				{
					return;
				}

				// Seek to new pts.
				Seek(pts);
			},
			[&]()									// OnScrubberEnd.
			{
				s_InteractionBarrier.Release(this);
			}
		};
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
				for (auto& keyval : m_MediaPlayers)
				{
					keyval.second->Play();
					m_Paused = false;
				}
			}
			else
			{
				for (auto& keyval : m_MediaPlayers)
				{
					keyval.second->Pause();
					m_Paused = true;
				}
			}
		}

		// Restart media.
		if (input.KeyPressed(core::Key::R))
		{
			Seek(0);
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

		for (auto& keyval : m_MediaPlayers)
		{
			// Only update if the media player is currently being displayed in the media player.
			if (m_MediaPlayerDisplayData[keyval.second->GetID()].displayVideo)
			{
				keyval.second->Update((int64)m_fPresentationTime);
			}
		}
	}

	void MediaPlayerState::Gui(float64 dt, core::Window& window)
	{
		// Display the video players.
		VideoPlayerGui();

		// Render the media controls.
		MediaControlsGui(window.GetInputHandler(), window.m_ContentScaleY);
	}


	void MediaPlayerState::AddMediaPlayer(std::unique_ptr<MediaPlayer> mediaPlayer)
	{

		// Retrieve the ID from the media player.
		uint32 id = mediaPlayer->GetID();

		// Setup display data.
		m_MediaPlayerDisplayData[id] = { true };
		m_RecreateVideoGuiLayout = true;

		// Add to media players.
		m_MediaPlayers[id] = std::move(mediaPlayer);

		// Seek to current PTS.
		m_MediaPlayers[id]->Seek((int64)m_fPresentationTime);
		m_Paused ? m_MediaPlayers[id]->Pause() : m_MediaPlayers[id]->Play();
	}

	std::unique_ptr<MediaPlayer> MediaPlayerState::RemoveMediaPlayer(uint32 playerID)
	{
		std::unique_ptr<MediaPlayer> player = std::move(m_MediaPlayers[playerID]);
		m_MediaPlayers.erase(playerID);

		return std::move(player);
	}

	void MediaPlayerState::EnableVideoPlayerGui(uint32 playerID)
	{
		m_MediaPlayerDisplayData[playerID].displayVideo = true;
		m_RecreateVideoGuiLayout = true;
	}

	void MediaPlayerState::DisableVideoPlayerGui(uint32 playerID)
	{
		m_MediaPlayerDisplayData[playerID].displayVideo = false;
		m_RecreateVideoGuiLayout = true;
	}


	void MediaPlayerState::Pause()
	{

		for (auto& keyvalue : m_MediaPlayers)
		{
			keyvalue.second->Pause();
		}

		m_Paused = true;
	}

	void MediaPlayerState::Play()
	{
		for (auto& keyvalue : m_MediaPlayers)
		{
			keyvalue.second->Play();
		}

		m_Paused = false;
	}

	bool MediaPlayerState::GetPaused()
	{
		return m_Paused;
	}


	void MediaPlayerState::Seek(uint64 pts)
	{
		bool paused = m_Paused;
		if (!paused)
		{
			Pause();
		}

		for (auto& keyval : m_MediaPlayers)
		{
			keyval.second->Seek(pts);
		}

		if (!paused)
		{
			Play();
		}

		m_fPresentationTime = (float64)pts;
	}

	void MediaPlayerState::SeekNextFrame()
	{
		uint64 frameSkip = LowestFrameOffset();

		if (frameSkip == 0) return;

		Seek((uint64)m_fPresentationTime + frameSkip);
	}

	void MediaPlayerState::SeekPreviousFrame()
	{
		uint64 frameSkip = glm::min(LowestFrameOffset(), (uint64)m_fPresentationTime);

		if (frameSkip == 0) return;

		Seek((uint64)m_fPresentationTime - frameSkip);
	}


	void MediaPlayerState::LoadVideoFromDisk()
	{
		string path;
		if (!FileDialogUtils::SelectSingleFileDialog(path, "Select file", { "*.mp4", "*.mkv" })) return;

		std::unique_ptr<VideoPlayer> mediaPlayer = std::make_unique<VideoPlayer>(path, *m_FmodSystem);
		AddMediaPlayer(std::move(mediaPlayer));

	}

	void MediaPlayerState::LoadAudioFromDisk()
	{
		string path;
		if (!FileDialogUtils::SelectSingleFileDialog(path, "Select file", { "*.mp3", "*.wav" })) return;

		std::unique_ptr<AudioPlayer> mediaPlayer = std::make_unique<AudioPlayer>(path, *m_FmodSystem);

		AddMediaPlayer(std::move(mediaPlayer));
	}


	void MediaPlayerState::VideoPlayerGui()
	{
		// Extract the video players from the media players.
		std::vector<VideoPlayer*> videoPlayers;

		for (auto& keyval : m_MediaPlayers)
		{
			VideoPlayer* videoPlayer = dynamic_cast<VideoPlayer*>(keyval.second.get());

			// MediaPlayer is not video player.
			if (!videoPlayer) continue;

			// Check if the video player should be displayed.
			if (!m_MediaPlayerDisplayData[keyval.second->GetID()].displayVideo) continue;

			// Add video player for GUI display.
			videoPlayers.push_back(videoPlayer);
		}

		// Display video's in GUI.
		if (ImGuiEx::CreateVideoDockWindow(videoPlayers.size(), m_RecreateVideoGuiLayout))
		{
			for (VideoPlayer*& player : videoPlayers)
			{
				if (ImGuiEx::BeginVideoPlayerFrameGui(player->GetVideoPlayerData()))
				{


					ImGuiEx::EndVideoPlayerFrameGui();
				}
			}

			m_RecreateVideoGuiLayout = false;
		}
	}

	void MediaPlayerState::MediaControlsGui(core::InputHandler& input, float32 contentScaleY)
	{
		m_MediaControlsParams.pts = uint64(m_fPresentationTime);
		m_MediaControlsParams.minPts = 0;

		for (auto& keyval : m_MediaPlayers)
		{
			MediaMetaData metadata = keyval.second->GetMetaData();
			uint64 duration = metadata.duration - metadata.playbackOffset;

			// Adjust the end if the duration for the media is greater.
			m_MediaControlsParams.maxPts = m_MediaControlsParams.maxPts > duration ? m_MediaControlsParams.maxPts : duration;
		}

		m_MediaControlsParams.paused = m_Paused;
		m_MediaControlsParams.controlsDisabled = m_MediaPlayers.size() == 0 && !s_InteractionBarrier.IsClaimed();

		ImGuiEx::MediaControlsGui(input, contentScaleY, m_MediaControlsParams);

	}


	uint64 MediaPlayerState::LowestFrameOffset()
	{
		// Find lowest FPS video. 
		Rational fps{ INT32_MAX,  1 };
		bool videoPlayerFound = false;

		for (auto& keyval : m_MediaPlayers)
		{
			VideoPlayer* videoPlayer = dynamic_cast<VideoPlayer*>(keyval.second.get());

			// MediaPlayer is not video player.
			if (!videoPlayer) continue;

			const VideoPlayerData& playerData = videoPlayer->GetVideoPlayerData();

			if ((float32(fps.num) / float32(fps.den)) >
				float32(playerData.frameRate.num) / float32(playerData.frameRate.den))
			{
				fps = playerData.frameRate;
			}
			videoPlayerFound = true;
		}

		if (!videoPlayerFound) return 0;

		// Convert fps to pts.
		return (float64)fps.num / (float64)fps.den + (float64)fps.num;
	}

}; // End of namespace app.