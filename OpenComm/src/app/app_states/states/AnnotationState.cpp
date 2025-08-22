#include "AnnotationState.h"

#include "OpenComm.h"

#include "app/app_states/AppStateMachine.h"
#include "app/utilities/FileDialogUtils.h"

#include "app/gui/annotation/AnnotationGui.h"
#include "app/gui/annotation/layers/ScrubberLayer.h"
#include "app/gui/annotation/layers/WaveLayer.h"

#include <IconFontCppHeaders/IconsFontAwesome7.h>

#include "MediaPlayerState.h";

namespace app
{
	AnnotationState::AnnotationState(std::unique_ptr<OCMProject> project)
		: m_Project(std::move(project))
	{
		SetMenuItems();

		// Setup the gui layers for each of the actors.
		const OCMProjectData& projectData = m_Project->GetProjectData();

		MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();

		if (!state)
		{
			OpenComm::GetStateMachine().PushState(std::make_unique<MediaPlayerState>());
			state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();

			// TODO: resolve missing media for each actor.
		}


		for (const auto& kv : projectData.actorData)
		{
			m_ActorGuiData[kv.second.actorID] =
			{
				{
					kv.first,
					kv.second.label,																		// label;
					dynamic_cast<VideoPlayer*>(state->GetMediaPlayer(kv.second.mediaPlayerID)) != nullptr,	// hasVideo;
					false,																					// muted;
					1.0f,																					// volume;
					false,																					// showThumbnails;
					true,																					// showVideoPlayer;
					0.0f,																					// minVolume;
					4.0f,																					// maxVolume;
					[&](uint32 id)																			// onToggleMute;
					{
						MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();

						if (!state)
						{
							m_ActorGuiData[id].controlParams.muted = !m_ActorGuiData[id].controlParams.muted;
							return;
						}

						MediaPlayer* mediaPlayer = state->GetMediaPlayer(kv.second.mediaPlayerID);

						if (!mediaPlayer)
						{
							return;
						}

						if (mediaPlayer->GetMuted())
						{
							mediaPlayer->UnMute();
							m_ActorGuiData[id].controlParams.muted = false;
						}
						else
						{
							mediaPlayer->Mute();
							m_ActorGuiData[id].controlParams.muted = true;
						}
					},
					[&](uint32 id)  // onToggleMuteOthers;
					{
						for (auto& kv : projectData.actorData)
						{
							if (kv.first == id) continue;
						}
					},
					[&](uint32 id) // onToggleThumbnails;
					{
						m_ActorGuiData[id].controlParams.showThumbnails = !m_ActorGuiData[id].controlParams.showThumbnails;

					},
					[&](uint32 id)  // onToggleVideoPlayer;
					{
						m_ActorGuiData[id].controlParams.showVideoPlayer = !m_ActorGuiData[id].controlParams.showVideoPlayer;
					},
					[&](uint32 id, float32 volume)	// onVolumeChange;
					{
						MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();
						m_ActorGuiData[id].controlParams.volume = volume;
						MediaPlayer* player = state->GetMediaPlayer(kv.second.mediaPlayerID);

						if (player)
						{
							player->SetVolume(volume);
						}
					}
				},
				SetupActorLayers(kv.second)
			};
		}
	}

	void AnnotationState::SetMenuItems()
	{
		string fileLabel = string("\xef\x85\x9b File");
		string projectLabel = string("\xef\x8c\x84 Project");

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

		// Add actor.
		AddMenuItem
		(
			projectLabel,
			{
				"\xee\x95\x81 Add actor",
				&s_MenuItemEnabled,
				nullptr,
				[&]()
				{
				// TODO: add actor to project.
			},
			core::KeyCombo
			{
				// No key-combo for this action.
			}
			}
		);

		// Remove actor.
		AddMenuItem
		(
			projectLabel,
			{
				"\xee\x95\x80 Remove actor",
				&s_MenuItemEnabled,
				nullptr,
				[&]()
				{
				// TODO: remove actor from project.
				// TODO: show warning:	Are you sure that you want to delete the actor from the project.
				//						this action cannot be undone. 
				// TODO: final screen:	Delete actor.
			},
			core::KeyCombo
			{
				// No key-combo for this action.
			}
			}
		);


		// Maximum priority for the file group.
		SetMenuItemGroupPriority(fileLabel, UINT32_MAX);
		SetMenuItemGroupPriority(projectLabel, 16);
	}

	std::vector<std::unique_ptr<ImGuiEx::AnnotationGuiLayer>> AnnotationState::SetupActorLayers(const OCMActorData& actor)
	{
		std::vector<std::unique_ptr<ImGuiEx::AnnotationGuiLayer>> layers;

		layers.push_back(std::make_unique<ImGuiEx::WaveLayer>());
		layers.push_back(std::make_unique<ImGuiEx::ScrubberLayer>());

		return layers;
	}


	std::unique_ptr<AnnotationState> AnnotationState::CreateNewProject(string name)
	{
		ProjectCreateData createData
		{
			name,		// Project name.
			{}			// Actor create data (empty).
		};

		// Try to create the project.
		return CreateNewProject(createData);
	}

	std::unique_ptr<AnnotationState> AnnotationState::CreateNewProject(ProjectCreateData createData)
	{
		// Create new project.
		std::unique_ptr<OCMProject> project = OCMProject::Create(createData);

		// If failed to create project return nullptr.
		if (!project)
		{
			return nullptr;
		}

		return std::unique_ptr<AnnotationState>(new AnnotationState(std::move(project)));
	}

	std::unique_ptr<AnnotationState> AnnotationState::CreateLoadFromDisk()
	{
		string path;

		if (!FileDialogUtils::SelectSingleFileDialog(path, "Project file", { "*.ocm" }))
		{
			// Return faillure when user did not successfully selected a file. 
			return nullptr;
		}

		// Create the project.
		std::unique_ptr<OCMProject> project = OCMProject::Load(path);

		// Return faillure when no project could be created from the selected file.
		if (!project)
		{
			return nullptr;
		}


		return std::unique_ptr<AnnotationState>(new AnnotationState(std::move(project)));
	}


	void AnnotationState::OnEnable(void* usrPtr)
	{

	}

	void AnnotationState::OnDisable(void* usrPtr)
	{

	}


	bool AnnotationState::HandleInput(float64 dt)
	{
		AppState::HandleInput(dt);

		return false;
	}

	void AnnotationState::Tick(float64 dt)
	{

	}

	void AnnotationState::Draw(float64 dt)
	{

	}

	void AnnotationState::Gui(float64 dt)
	{

		if (ImGuiEx::BeginAnnotationGui(m_AnnotationGuiCtx))
		{

			for (auto& kv : m_ActorGuiData)
			{
				ImGuiEx::ConstructActorGui(m_AnnotationGuiCtx, kv.second);
			}

			ImGuiEx::EndAnnotationGui(m_AnnotationGuiCtx);

		}
	}

}; // End of namespace app.