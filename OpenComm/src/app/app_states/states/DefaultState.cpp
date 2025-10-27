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

#include "overlays/TextInputOverlayState.h"
#include "LLMState.h"


namespace app
{

	DefaultState::DefaultState()
	{

		// New project.
		MenuItem newProjectItem{};
		newProjectItem.label = string(ICON_FA_SQUARE_PLUS " New project");
		newProjectItem.enabled = &s_MenuItemEnabled;
		newProjectItem.selected = nullptr;
		newProjectItem.onClick = [&]()
			{
				TextInputOverlayStateParams params;
				params.title = string("Create project");
				params.inputTextLabel = string("Project name");
				params.maxInputLength = 32;
				params.text = string();
				params.onCancel = []() {};
				params.onContinue = [&](string name) { CreateNewProject(name); };

				OpenComm::StateMachine().PushState(std::make_unique<TextInputOverlayState>(params));
			};
		newProjectItem.shortcut = core::KeyCombo		// Ctrl + N
		{
			{ core::Key::LeftControl,	core::KeyState::Down },
			{ core::Key::N,				core::KeyState::Pressed }
		};

		AddMenuItem(m_FileGroupLabel, newProjectItem);

		// Load project.
		MenuItem loadProjectItem{};
		loadProjectItem.label = string(ICON_FA_FOLDER_OPEN " Load project");
		loadProjectItem.enabled = &s_MenuItemEnabled;
		loadProjectItem.selected = nullptr;
		loadProjectItem.onClick = [&]() { LoadProject(); };
		loadProjectItem.shortcut = core::KeyCombo		// Ctrl + L
		{
			{ core::Key::LeftControl,	core::KeyState::Down },
			{ core::Key::L,				core::KeyState::Pressed }
		};
		AddMenuItem(m_FileGroupLabel, loadProjectItem);


		// Load Media.
		MenuItem loadMediaItem{};
		loadMediaItem.label = string(ICON_FA_FILE_VIDEO " Load media");
		loadMediaItem.enabled = &s_MenuItemEnabled;
		loadMediaItem.selected = nullptr;
		loadMediaItem.onClick = [&]() { LoadMediaPlayer(); };
		loadMediaItem.shortcut = core::KeyCombo		// Ctrl + M
		{
			{ core::Key::LeftControl,	core::KeyState::Down },
			{ core::Key::M,				core::KeyState::Pressed }
		};
		AddMenuItem(m_MediaGroupLabel, loadMediaItem);

		// Clear Media.
		MenuItem clearMediaItem{};
		clearMediaItem.label = string(ICON_FA_VIDEO_SLASH " Clear media");
		clearMediaItem.enabled = &s_MenuItemEnabled;
		clearMediaItem.selected = nullptr;
		clearMediaItem.onClick = [&]() { ClearMediaPlayers(); };
		clearMediaItem.shortcut = core::KeyCombo{};
		AddMenuItem(m_MediaGroupLabel, clearMediaItem);

	}


	void DefaultState::OnEnable(void* usrPtr)
	{
		AppState::OnEnable(nullptr);

		OpenComm::StateMachine().PushState(std::make_unique<LLMState>());
	}

	void DefaultState::OnDisable(void* usrPtr)
	{
		OpenComm::StateMachine().RemoveState<LLMState>();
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
		AppState::Gui(dt);
	}

	MediaPlayerState* DefaultState::GetOrCreateMediaPlayerState()
	{
		// Check if MediaPlayerState exists.
		MediaPlayerState* state = OpenComm::StateMachine().FindState<MediaPlayerState>();
		// State does not yet exist. Create new media player state.
		if (state == nullptr)
		{
			// Create media player state.
			std::unique_ptr<MediaPlayerState> mediaPlayerState = std::make_unique<MediaPlayerState>();
			// Add state to state machine.
			OpenComm::StateMachine().PushState(std::move(mediaPlayerState));

			state = OpenComm::StateMachine().FindState<MediaPlayerState>();
		}

		return state;
	}

	void DefaultState::LoadMediaPlayer()
	{
		string path;
		if (!FileDialogUtils::SelectSingleFileDialog(path, "Media file", FileDialogUtils::GetSupportedMediaExtensions()))
		{
			return;
		}

		// Construct the media player.
		std::unique_ptr<MediaPlayer> mediaPlayer = MediaPlayer::Create(path);

		if (!mediaPlayer)
		{
			return;
		}

		uint32 playerID = mediaPlayer->id();

		// Find the MediaPlayerState.
		MediaPlayerState* state = GetOrCreateMediaPlayerState();

		state->AddMediaPlayer(std::move(mediaPlayer));

	}

	void DefaultState::ClearMediaPlayers()
	{
		MediaPlayerState* mediaPlayerState = GetOrCreateMediaPlayerState();

		std::vector<uint32> ids(mediaPlayerState->MediaPlayerIDs().begin(), mediaPlayerState->MediaPlayerIDs().end());
		for (const uint32 id : ids)
		{
			mediaPlayerState->RemoveMediaPlayer(id);
		}
	}


	void DefaultState::CreateNewProject(string projectName)
	{
		// Create the AnnotationState.
		std::unique_ptr<AppState> state = AnnotationState::CreateNewProject(projectName);

		// On faillure.
		if (!state) return;

		// Swap to annotation state.
		OpenComm::StateMachine().SwapState<DefaultState>(std::move(state), nullptr, nullptr);
	}

	void DefaultState::LoadProject()
	{

		// Create the AnnotationState.
		std::unique_ptr<AppState> state = AnnotationState::LoadFromDisk();

		// On faillure.
		if (!state) return;

		// Swap to annotation state.
		OpenComm::StateMachine().SwapState<DefaultState>(std::move(state), nullptr, nullptr);
	}


}; // End of namespace app.