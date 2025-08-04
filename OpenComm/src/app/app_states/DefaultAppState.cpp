#include "DefaultAppState.h"


namespace app
{
	DefaultAppState::DefaultAppState(std::vector<MenuItemGroup> menuItems, FMOD::System& fmodSystem)
		: AppState(menuItems)
	{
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