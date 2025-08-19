#include "DefaultState.h"
#include "OpenComm.h"
#include "app/app_states/AppStateMachine.h"

#include <IconFontCppHeaders/IconsFontAwesome7.h>
#include "app/utilities/StringUtils.h"
#include "app/utilities/FileDialogUtils.h"

#include "app/media/VideoPlayer.h"
#include "AnnotationState.h"

#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>
#include <core/debug/Log.h>

namespace app
{

	DefaultState::DefaultState(AppStateMachine& stateMachine)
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
				[&]() { OpenComm::GetWindow().SignalClose(); },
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
					if (s_InteractionBarrier.TryClaim(this))
					{
						// Immediately release. 
						s_InteractionBarrier.Release(this);
						LoadProject(stateMachine);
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
					LoadVideo(stateMachine);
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
					LoadAudio(stateMachine);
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

				// A name is required. 
				// TODO: add popup displaying this to the user.
				if (name.empty()) return;

				CreateNewProject(name, stateMachine);
			},
			[&]() { s_InteractionBarrier.Release(this); }		//	OnCancel
		};


		// Maximum priority for the file group.
		SetMenuItemGroupPriority(fileLabel, UINT32_MAX);
	}


	void DefaultState::OnEnable(void* usrPtr)
	{
	}

	void DefaultState::OnDisable(void* usrPtr)
	{

	}


	bool DefaultState::HandleInput(float64 dt)
	{

		// Call base input for handling menu item shortcuts.
		AppState::HandleInput(dt);

		return false;
	}

	void DefaultState::Tick(float64 dt)
	{

	}

	void DefaultState::Draw(float64 dt)
	{

	}

	void DefaultState::Gui(float64 dt)
	{
		// Always call the GUI code for the overlay.
		ImGuiEx::CreateProjectOverlayGui(m_CreateProjectOverlayParams);
	}


	MediaPlayerState* DefaultState::GetOrCreateMediaPlayerState(AppStateMachine& stateMachine)
	{
		// Check if MediaPlayerState exists.
		MediaPlayerState* state = stateMachine.FindState<MediaPlayerState>();
		// State does not yet exist. Create new media player state.
		if (state == nullptr)
		{
			// Create media player state.
			std::unique_ptr<MediaPlayerState> mediaPlayerState = std::make_unique<MediaPlayerState>();
			// Add state to state machine.
			stateMachine.PushState(std::move(mediaPlayerState));

			state = stateMachine.FindState<MediaPlayerState>();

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

	void DefaultState::LoadVideo(AppStateMachine& stateMachine)
	{
		string path;
		if (!FileDialogUtils::SelectSingleFileDialog(path, "Select file", { "*.mp4", "*.mkv" })) return;

		// Create the media player.
		std::unique_ptr<VideoPlayer> mediaPlayer = std::make_unique<VideoPlayer>(path);
		uint32 playerID = mediaPlayer->GetID();

		// Find the MediaPlayerState.
		MediaPlayerState* state = GetOrCreateMediaPlayerState(stateMachine);

		state->AddMediaPlayer(std::move(mediaPlayer));

		// Add ActorData for the MediaPlayer.
		m_ActorCreationData[playerID] =
		{
			path,
			playerID
		};
	}

	void DefaultState::LoadAudio(AppStateMachine& stateMachine)
	{
		string path;
		if (!FileDialogUtils::SelectSingleFileDialog(path, "Select file", { "*.mp3", "*.wav" })) return;

		// Create the media player.
		std::unique_ptr<AudioPlayer> mediaPlayer = std::make_unique<AudioPlayer>(path);
		uint32 playerID = mediaPlayer->GetID();

		// Find the MediaPlayerState.
		MediaPlayerState* state = GetOrCreateMediaPlayerState(stateMachine);

		state->AddMediaPlayer(std::move(mediaPlayer));

		// Add ActorData for the MediaPlayer.
		m_ActorCreationData[playerID] =
		{
			path,
			playerID
		};
	}


	void DefaultState::CreateNewProject(string projectName, AppStateMachine& stateMachine)
	{
		ProjectCreateData createData
		{
			projectName,
			{}
		};

		// Add actors to create data.
		for (auto& keyval : m_ActorCreationData)
		{
			createData.actors.push_back(keyval.second);
		}

		// Create the AnnotationState.
		std::unique_ptr<AppState> state = AnnotationState::CreateNewProject(createData, stateMachine);

		// On faillure.
		if (!state) return;

		// Swap to annotation state.
		stateMachine.ReplaceState<DefaultState>(std::move(state), nullptr, nullptr);
	}

	void DefaultState::LoadProject(AppStateMachine& stateMachine)
	{

		// Create the AnnotationState.
		std::unique_ptr<AppState> state = AnnotationState::CreateLoadFromDisk(stateMachine);

		// On faillure.
		if (!state) return;

		// Swap to annotation state.
		stateMachine.ReplaceState<DefaultState>(std::move(state), nullptr, nullptr);
	}




}; // End of namespace app.