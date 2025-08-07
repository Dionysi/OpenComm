#include "DefaultAppState.h"
#include <IconFontCppHeaders/IconsFontAwesome5.h>
#include <core/debug/Log.h>

#include "app/gui/videoplayer/VideoPlayerFrameGui.h"

namespace app
{
	DefaultAppState::DefaultAppState(std::vector<MenuItemGroup> menuItems, FMOD::System& fmodSystem, core::Window& window)
		: AppState(menuItems)
	{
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

		MenuItem create
		{
			"\xef\x81\xa7 Create",
			true,
			[&]() { core::Debug::Log("Create"); },
			core::KeyCombo
			{
				{
					core::Key::LeftControl,
					core::KeyState::Down
				},
				{
					core::Key::N,
					core::KeyState::Pressed
				}
			}
		};

		fileGroup.items.push_back(exit);
		fileGroup.items.push_back(create);

		// Add the items to the menu bar.
		m_MenuBarItems.push_back(fileGroup);

		window.RegisterWindowResizeCallback
		(
			this, 
			[&](void* ptr, int32 width, int32 height) 
			{ 
				m_RebuildVideoPlayerGrid = true; 
				core::Debug::Log("Rebuild"); 
			}
		);

		m_MediaPlayer = std::make_unique<VideoPlayer>(string("C:\\Users\\Dionysis\\Desktop\\SampleVideo_1280x720_1mb.mp4"), fmodSystem);
	}

	void DefaultAppState::OnEnable(void* usrPtr)
	{
		m_MediaPlayer->Play();
	}

	void DefaultAppState::OnDisable(void* usrPtr)
	{
		m_MediaPlayer->Pause();

		if (usrPtr)
		{
			// Deregister the window resize callback function.
			DefaultAppStateOnDisableData* disableData = (DefaultAppStateOnDisableData*)usrPtr;
			disableData->window.DeregisterWindowResizeCallback(this);
		}
	}

	bool DefaultAppState::HandleInput(float64 dt, core::Window& window)
	{

		// Call base input for handling menu item shortcuts.
		AppState::HandleInput(dt, window);


		core::InputHandler& input = window.GetInputHandler();

		if (input.KeyPressed(core::Key::Space))
		{
			m_MediaPlayer->GetPaused() ? m_MediaPlayer->Play() : m_MediaPlayer->Pause();
		}

		if (input.KeyPressed(core::Key::M))
		{
			m_MediaPlayer->GetMuted() ? m_MediaPlayer->UnMute() : m_MediaPlayer->Mute();
		}

		if (input.KeyPressed(core::Key::R))
		{
			// Seek back to the beginning of the video.
			if (m_MediaPlayer->Seek(0))
			{
				m_fPresentationTime = 0.0;
			}
		}


		return false;
	}

	void DefaultAppState::Tick(float64 dt, core::Window& window)
	{
		// Increment the presentation time (convert to ms).
		m_fPresentationTime += dt * 1000.0;
	}

	void DefaultAppState::Draw(float64 dt, core::Window& window)
	{
		// Update the media players.
		m_MediaPlayer->Update((int64)m_fPresentationTime);
	}

	void DefaultAppState::Gui(float64 dt, core::Window& window)
	{
		// Create the video player main docking window.
		if (ImGuiEx::CreateVideoDockWindow(3, m_RebuildVideoPlayerGrid))
		{
			const VideoFrameData& frame = ((VideoPlayer*)m_MediaPlayer.get())->GetVideoFrameData();

			if (ImGuiEx::BeginVideoPlayerFrameGui(frame))
			{
				// Optional, render additional video information to the docked window.
			}

			ImGuiEx::EndVideoPlayerFrameGui();

			if (ImGuiEx::BeginVideoPlayerFrameGui(frame))
			{
				// Optional, render additional video information to the docked window.
			}

			ImGuiEx::EndVideoPlayerFrameGui();

			if (ImGuiEx::BeginVideoPlayerFrameGui(frame))
			{
				// Optional, render additional video information to the docked window.
			}

			ImGuiEx::EndVideoPlayerFrameGui();

			if (ImGuiEx::BeginVideoPlayerFrameGui(frame))
			{
				// Optional, render additional video information to the docked window.
			}

			ImGuiEx::EndVideoPlayerFrameGui();


			// Always set to false after rendering the video players.
			m_RebuildVideoPlayerGrid = false;
		}

	}

}; // End of namespace app.