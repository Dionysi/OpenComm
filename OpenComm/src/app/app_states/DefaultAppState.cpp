#include "DefaultAppState.h"
#include <IconFontCppHeaders/IconsFontAwesome5.h>
#include <core/debug/Log.h>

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

		m_MediaPlayer = std::make_unique<VideoPlayer>(string("C:\\Users\\Dionysis\\Desktop\\SampleVideo_1280x720_1mb.mp4"), fmodSystem);
		//m_MediaPlayer = std::make_unique<AudioPlayer>(string("C:\\Users\\Dionysis\\Desktop\\Marah 20-03-2020 15.03.mp4"), fmodSystem);
	}

	void DefaultAppState::OnEnable(void* usrPtr)
	{
		m_MediaPlayer->Play();
	}

	void DefaultAppState::OnDisable(void* usrPtr)
	{
		m_MediaPlayer->Pause();
	}

	bool DefaultAppState::HandleInput(float64 dt, core::Window& window)
	{

		// Call base input for handling menu item shortcuts.
		AppState::HandleInput(dt, window);


		return false;
	}

	void DefaultAppState::Tick(float64 dt, core::Window& window)
	{

	}

	void DefaultAppState::Draw(float64 dt, core::Window& window)
	{

	}

	void DefaultAppState::Gui(float64 dt, core::Window& window)
	{

	}

}; // End of namespace app.