#include "DefaultState.h"
#include "AppStateMachine.h"
#include "app/utilities/FileDialogUtils.h"
#include "app/media/VideoPlayer.h"
#include <IconFontCppHeaders/IconsFontAwesome5.h>
#include <app/project/Project.h>

namespace app
{

	DefaultState::DefaultState(AppStateMachine* stateMachine, core::Window& window)
		:m_AppStateMachine(stateMachine)
	{

		string fileLabel = string("\xef\x85\x9b File");

		// Exit.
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

		// New project.
		AddMenuItem
		(
			fileLabel,
			{
				"\xef\x83\xbe New project",
				&s_MenuItemEnabled,
				nullptr,
				[&]()
				{
					if (s_InteractionBarrier.TryClaim(this))
					{
						m_CreateProjectOverlayParams.openPopup = true;
					}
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

		// Load project.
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

		// Load video.
		AddMenuItem
		(
			fileLabel,
			{
				"\xef\x81\xa7 Load video",
				&s_MenuItemEnabled,
				nullptr,
				[&]()
				{
					LoadVideo();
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

		// Load audio.
		AddMenuItem
		(
			fileLabel,
			{
				"\xef\x81\xa7 Load audio",
				&s_MenuItemEnabled,
				nullptr,
				[&]()
				{
					LoadAudio();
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


		m_CreateProjectOverlayParams =
		{
			false,												// openPopup
			12,													// maxNameLength
			[&](string name)									// OnCreate
			{
				s_InteractionBarrier.Release(this);
				CreateNewProject(name);
			},
			[&]() { s_InteractionBarrier.Release(this); }		//	OnCancel
		};
	}


	void DefaultState::OnEnable(void* usrPtr)
	{
		// Check if MediaPlayerState exists.
		MediaPlayerState* state = m_AppStateMachine->FindState<MediaPlayerState>();
		// State does not yet exist. Create new media player state.
		if (state)
		{
			// Register callback function.
			state->AddOnMediaPlayerRemovedCallback
			(
				this,
				[&](uint32 id)
				{
					m_ActorCreationData.erase(id);
				}
			);
		}
	}

	void DefaultState::OnDisable(void* usrPtr)
	{
		// Check if MediaPlayerState exists.
		MediaPlayerState* state = m_AppStateMachine->FindState<MediaPlayerState>();
		// State does not yet exist. Create new media player state.
		if (state)
		{
			// Register callback function.
			state->RemoveOnMediaPlayerRemovedCallback(this);
		}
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
		// Always call the GUI code for the overlay.
		ImGuiEx::CreateProjectOverlayGui(m_CreateProjectOverlayParams);
	}


	MediaPlayerState* DefaultState::GetOrCreateMediaPlayerState()
	{
		// Check if MediaPlayerState exists.
		MediaPlayerState* state = m_AppStateMachine->FindState<MediaPlayerState>();
		// State does not yet exist. Create new media player state.
		if (state == nullptr)
		{
			// Create media player state.
			std::unique_ptr<MediaPlayerState> mediaPlayerState = std::make_unique<MediaPlayerState>(*m_Window);
			// Add state to state machine.
			m_AppStateMachine->PushState(std::move(mediaPlayerState));

			state = m_AppStateMachine->FindState<MediaPlayerState>();

			// Register callback function.
			state->AddOnMediaPlayerRemovedCallback
			(
				this,
				[&](uint32 id)
				{
					m_ActorCreationData.erase(id);
				}
			);
		}

		return state;
	}

	void DefaultState::LoadVideo()
	{
		string path;
		if (!FileDialogUtils::SelectSingleFileDialog(path, "Select file", { "*.mp4", "*.mkv" })) return;

		// Create the media player.
		std::unique_ptr<VideoPlayer> mediaPlayer = std::make_unique<VideoPlayer>(path);
		uint32 playerID = mediaPlayer->GetID();

		// Find the MediaPlayerState.
		MediaPlayerState* state = GetOrCreateMediaPlayerState();

		state->AddMediaPlayer(std::move(mediaPlayer));

		// Add ActorData for the MediaPlayer.
		m_ActorCreationData[playerID] =
		{
			path
		};
	}

	void DefaultState::LoadAudio()
	{
		string path;
		if (!FileDialogUtils::SelectSingleFileDialog(path, "Select file", { "*.mp3", "*.wav" })) return;

		// Create the media player.
		std::unique_ptr<AudioPlayer> mediaPlayer = std::make_unique<AudioPlayer>(path);
		uint32 playerID = mediaPlayer->GetID();

		// Find the MediaPlayerState.
		MediaPlayerState* state = GetOrCreateMediaPlayerState();

		state->AddMediaPlayer(std::move(mediaPlayer));

		// Add ActorData for the MediaPlayer.
		m_ActorCreationData[playerID] =
		{
			path
		};
	}


	void DefaultState::CreateNewProject(string projectName)
	{
		ProjectData data
		{
			projectName,
			{}
		};

		MediaPlayerState* state = GetOrCreateMediaPlayerState();

		for (auto& actor : m_ActorCreationData)
		{
			

			string label;
			uint32 participantID;
			string mediaPath = actor.second.mediaPath;
			uint64 playbackOffset;
			uint32 mediaPlayerID = actor.first;

			data.actorData.push_back
			(
				{
					label,
					participantID,
					mediaPath,
					playbackOffset,
					mediaPlayerID
				}
			);
		}
	}




}; // End of namespace app.