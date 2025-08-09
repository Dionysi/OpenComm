#include "MediaPlayerState.h"
#include "app/utilities/FileDialogUtils.h"
#include "app/gui/videoplayer/VideoPlayerGui.h"
#include "app/utilities/PTSFormatUtils.h"

#include <IconFontCppHeaders/IconsFontAwesome5.h>
#include <ImGui/imgui_internal.h>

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
		m_MenuBarItems.push_back(viewGroup);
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
			for (auto& keyval : m_MediaPlayers)
			{
				keyval.second->Seek(0);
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
		MediaControlsGui(window);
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
				if (ImGuiEx::BeginVideoPlayerFrameGui(player->GetVideoFrameData()))
				{


					ImGuiEx::EndVideoPlayerFrameGui();
				}
			}

			m_RecreateVideoGuiLayout = false;
		}
	}

	void MediaPlayerState::MediaControlsGui(core::Window& window)
	{
		ImGuiWindowFlags windowFlags =
			ImGuiWindowFlags_NoCollapse;


		if (ImGui::Begin("Media controls", nullptr, windowFlags))
		{

			// Find the start and the end for each of the media players.
			uint64 start = 0, end = 0;

			for (auto& keyval : m_MediaPlayers)
			{
				MediaMetaData metadata = keyval.second->GetMetaData();
				uint64 duration = metadata.duration - metadata.playbackOffset;

				// Adjust the end if the duration for the media is greater.
				end = end > duration ? end : duration;
			}

			// Calculate the width of the scrubber.
			float32 contentWidth = ImGui::GetContentRegionAvail().x;
			float32 contentHeight = 50 * window.m_ContentScaleY;

			ImGuiStyle style = ImGui::GetStyle();
			//ImGui::SetWindowSize({ contentWidth, contentHeight });

			// Create a region for the media control buttons.
			ImGui::PushStyleColor(ImGuiCol_FrameBg, style.Colors[ImGuiCol_WindowBg]);
			if (ImGui::BeginChildFrame(ImGui::GetID("media-control-buttons"), { contentWidth, contentHeight * 0.67f }))
			{

				// Calculate the button size. 
				ImVec2 avail = ImGui::GetContentRegionAvail();
				ImVec2 buttonSize{ avail.y, avail.y };

				// Calculate horizontal spacing.
				float32 horizontalSpacing = avail.x * 0.5f - (buttonSize.x * 3.0f + 2.0f * style.ItemSpacing.x) * 0.5f;
				ImGui::SetCursorPosX(horizontalSpacing);

				ImGui::BeginDisabled(m_MediaPlayers.size() == 0);
				// Skip to nearest frame back.
				if (ImGui::Button(ICON_FA_BACKWARD, buttonSize))
				{

				}
				ImGui::SameLine();
				// Toggle play/pause.
				if (ImGui::Button(m_Paused ? ICON_FA_PLAY : ICON_FA_PAUSE, buttonSize))
				{
					if (m_Paused) Play();
					else Pause();
				}
				ImGui::SameLine();
				// Go to nearest frame forward.
				if (ImGui::Button(ICON_FA_FORWARD, buttonSize))
				{

				}
				ImGui::EndDisabled();

			} // End of drawing media control buttons.

			ImGui::PopStyleColor(); // Pop color pushed with ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetStyle().Colors[ImGuiCol_WindowBg]);
			ImGui::EndChildFrame();


			// Create the region for the timeline scrubber.
			ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetStyle().Colors[ImGuiCol_WindowBg]);
			if (ImGui::BeginChildFrame(ImGui::GetID("media-control-scrubber"), { contentWidth, contentHeight * 0.33f }))
			{
				// Get timestamps as strings.
				string pts = PTSFormatUtils::MillisecondsToString((uint64)m_fPresentationTime);
				string max = PTSFormatUtils::MillisecondsToString(end - start);

				// Calculate the leftover space.
				ImVec2 pos = ImGui::GetCursorScreenPos();
				ImVec2 avail = ImGui::GetContentRegionAvail();

				ImGuiContext* g = ImGui::GetCurrentContext();
				ImGuiWindow* window = g->CurrentWindow;

				// Add text for pts.
				ImVec2 textSizePts = ImGui::CalcTextSize(pts.c_str());
				float32 fontSizePts = 0.8f * avail.y;
				float32 fontScalePts = fontSizePts / g->FontSize;
				textSizePts = ImVec2{ textSizePts.x * fontScalePts, textSizePts.y * fontScalePts };

				ImVec2 textPosPts = { pos.x + style.ItemSpacing.x + style.FramePadding.x, pos.y + 0.1f * avail.y };
				window->DrawList->AddText(g->Font, fontSizePts, textPosPts, ImGui::ColorConvertFloat4ToU32(style.Colors[ImGuiCol_Text]), pts.c_str());

				// Add text for max.
				ImVec2 textSizeMax = ImGui::CalcTextSize(max.c_str());
				float32 fontSizeMax = 0.8f * avail.y;
				float32 fontScaleMax = fontSizeMax / g->FontSize;
				textSizeMax = ImVec2{ textSizeMax.x * fontScaleMax, textSizeMax.y * fontScaleMax };

				ImVec2 textPosMax = { pos.x + avail.x - style.ItemSpacing.x - textSizePts.x - style.FramePadding.x, pos.y + 0.1f * avail.y };
				window->DrawList->AddText(g->Font, fontSizeMax, textPosMax, ImGui::ColorConvertFloat4ToU32(style.Colors[ImGuiCol_Text]), max.c_str());

				// Draw the scrubber.
				float32 scrubberWidth = (textPosMax.x - style.ItemSpacing.x - style.FramePadding.x) - (textPosPts.x + textSizePts.x + style.ItemSpacing.x - style.FramePadding.x);
				float32 scrubberHeight = avail.y * 0.5f;

				ImVec2 scrubberMin{ textPosPts.x + textSizePts.x + style.ItemSpacing.x, pos.y + 0.25f * avail.y };
				ImVec2 scrubberMax{ scrubberMin.x + scrubberWidth, scrubberMin.y + scrubberHeight };
				window->DrawList->AddRectFilled(scrubberMin, scrubberMax, ImGui::ColorConvertFloat4ToU32(style.Colors[ImGuiCol_::ImGuiCol_TextDisabled]), style.FrameRounding);

				// Add progress bar if we have any media in the tool.
				if (end > 0)
				{
					ImVec2 scrubberProgressMax{ scrubberMin.x + scrubberWidth * (float32)glm::min(1.0, (m_fPresentationTime / (float64)end)), scrubberMin.y + scrubberHeight};
					window->DrawList->AddRectFilled(scrubberMin, scrubberProgressMax, 0xFFFFFFFF, style.FrameRounding);
				}

				// TODO: add seeking controls via scroll bar. 

			} // End of drawing media scrubber bar.

			ImGui::PopStyleColor(); // Pop color pushed with ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetStyle().Colors[ImGuiCol_WindowBg]);
			ImGui::EndChildFrame();

		}; // End of ImGui::Begin().

		ImGui::End();
	}

}; // End of namespace app.