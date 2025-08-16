#include "DefaultState.h"
#include "AppStateMachine.h"
#include "app/utilities/FileDialogUtils.h"
#include "app/media/VideoPlayer.h"
#include <IconFontCppHeaders/IconsFontAwesome5.h>

namespace app
{

	DefaultState::DefaultState(AppStateMachine* stateMachine, core::Window& window)
		:m_AppStateMachine(stateMachine)
	{

		string fileLabel = string("\xef\x85\x9b File");

		AddMenuItem
		(
			fileLabel,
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
			}
		);

		AddMenuItem
		(
			fileLabel,
			{
				"\xef\x83\xbe New project",
				&s_MenuItemEnabled,
				nullptr,
				[&]()
				{
					// TODO.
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
						core::Key::P,
						core::KeyState::Pressed
					}
				}
			}
		);

		AddMenuItem
		(
			fileLabel,
			{
				"\xef\x81\xbc Load project",
				&s_MenuItemEnabled,
				nullptr,
				[&]()
				{
					// TODO.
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
						core::Key::P,
						core::KeyState::Pressed
					}
				}
			}
		);

		AddMenuItem
		(
			fileLabel,
			{
				"\xef\x81\xa7 Load video",
				&s_MenuItemEnabled,
				nullptr,
				[&]()
				{
					// Check if MediaPlayerState exists.
					MediaPlayerState* state = m_AppStateMachine->FindState<MediaPlayerState>();
					// State does not yet exist. Create new media player state.
					if (state == nullptr)
					{
						// Create media player state.
						std::unique_ptr<MediaPlayerState> mediaPlayerState = std::make_unique<MediaPlayerState>(window);
						// Add state to state machine.
						m_AppStateMachine->PushState(std::move(mediaPlayerState));

						state = m_AppStateMachine->FindState<MediaPlayerState>();
					}

					LoadVideoFromDisk(state);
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
			}
		);

		AddMenuItem
		(
			fileLabel,
			{
				"\xef\x81\xa7 Load audio",
				&s_MenuItemEnabled,
				nullptr,
				[&]()
				{
					// Check if MediaPlayerState exists.
					MediaPlayerState* state = m_AppStateMachine->FindState<MediaPlayerState>();
					// State does not yet exist. Create new media player state.
					if (state == nullptr)
					{
						// Create media player state.
						std::unique_ptr<MediaPlayerState> mediaPlayerState = std::make_unique<MediaPlayerState>(window);
						// Add state to state machine.
						m_AppStateMachine->PushState(std::move(mediaPlayerState));

						state = m_AppStateMachine->FindState<MediaPlayerState>();
					}

					LoadAudioFromDisk(state);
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
			}
		);
	}


	void DefaultState::OnEnable(void* usrPtr)
	{

	}

	void DefaultState::OnDisable(void* usrPtr)
	{

	}


	bool DefaultState::HandleInput(float64 dt, core::Window& window)
	{

		// Call base input for handling menu item shortcuts.
		AppState::HandleInput(dt, window);

		return false;
	}

	void DefaultState::Tick(float64 dt, core::Window& window)
	{

	}

	void DefaultState::Draw(float64 dt, core::Window& window)
	{

	}

	void DefaultState::Gui(float64 dt, core::Window& window)
	{

	}


	void DefaultState::LoadVideoFromDisk(MediaPlayerState* mediaPlayerState)
	{
		string path;
		if (!FileDialogUtils::SelectSingleFileDialog(path, "Select file", { "*.mp4", "*.mkv" })) return;

		std::unique_ptr<VideoPlayer> mediaPlayer = std::make_unique<VideoPlayer>(path);
		mediaPlayerState->AddMediaPlayer(std::move(mediaPlayer));

	}

	void DefaultState::LoadAudioFromDisk(MediaPlayerState* mediaPlayerState)
	{
		string path;
		if (!FileDialogUtils::SelectSingleFileDialog(path, "Select file", { "*.mp3", "*.wav" })) return;

		std::unique_ptr<AudioPlayer> mediaPlayer = std::make_unique<AudioPlayer>(path);
		mediaPlayerState->AddMediaPlayer(std::move(mediaPlayer));
	}

}; // End of namespace app.