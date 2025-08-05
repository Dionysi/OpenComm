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
					{
						core::Key::LeftControl,
						core::KeyState::Down
					},
					{
						core::Key::W,
						core::KeyState::Pressed
					}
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
					{
						core::Key::LeftControl,
						core::KeyState::Down
					},
					{
						core::Key::N,
						core::KeyState::Pressed
					}
				}
			}
		};

		fileGroup.items.push_back(exit);
		fileGroup.items.push_back(create);

		// Add the items to the menu bar.
		m_MenuBarItems.push_back(fileGroup);

		// Load audio track for testing.
		m_AudioPlayer = std::make_unique<AudioPlayer>("C:\\Users\\Dionysis\\Desktop\\Sisters.mp3", fmodSystem);
	}

	void DefaultAppState::OnEnable(void* usrPtr)
	{
		m_AudioPlayer->Play();
	}

	void DefaultAppState::OnDisable(void* usrPtr)
	{
		m_AudioPlayer->Pause();
	}

	bool DefaultAppState::HandleInput(float64 dt, core::Window& window)
	{

		// Call base input for handling menu item shortcuts.
		AppState::HandleInput(dt, window);

		core::InputHandler& input = window.GetInputHandler();

		if (input.KeyPressed(core::Key::M))
		{
			m_AudioPlayer->GetMuted() ? m_AudioPlayer->UnMute() : m_AudioPlayer->Mute();
		}

		if (input.KeyPressed(core::Key::Space))
		{
			m_AudioPlayer->GetPaused() ? m_AudioPlayer->Play() : m_AudioPlayer->Pause();
		}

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