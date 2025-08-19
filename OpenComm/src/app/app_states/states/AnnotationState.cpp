#include "AnnotationState.h"

#include "OpenComm.h"

#include "app/app_states/AppStateMachine.h"
#include "app/utilities/FileDialogUtils.h"

#include "app/gui/annotation/AnnotationGui.h"
#include "app/gui/annotation/layers/ScrubberLayer.h"
#include "app/gui/annotation/layers/WaveLayer.h"

#include <IconFontCppHeaders/IconsFontAwesome7.h>

namespace app
{
	AnnotationState::AnnotationState(std::unique_ptr<OCMProject> project, AppStateMachine& stateMachine)
		: m_Project(std::move(project))
	{
		SetMenuItems();

		// Setup the gui layers for each of the actors.
		const OCMProjectData& projectData = m_Project->GetProjectData();

		for (const OCMActorData& actor : projectData.actorData)
		{
			m_ActorGuiLayers[actor.actorID] = SetupActorLayers(actor);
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


	std::unique_ptr<AnnotationState> AnnotationState::CreateNewProject(string name, AppStateMachine& stateMachine)
	{
		ProjectCreateData createData
		{
			name,		// Project name.
			{}			// Actor create data (empty).
		};

		// Try to create the project.
		return CreateNewProject(createData, stateMachine);
	}

	std::unique_ptr<AnnotationState> AnnotationState::CreateNewProject(ProjectCreateData createData, AppStateMachine& stateMachine)
	{
		// Create new project.
		std::unique_ptr<OCMProject> project = OCMProject::Create(createData);

		// If failed to create project return nullptr.
		if (!project)
		{
			return nullptr;
		}


		return std::unique_ptr<AnnotationState>(new AnnotationState(std::move(project), stateMachine));
	}

	std::unique_ptr<AnnotationState> AnnotationState::CreateLoadFromDisk(AppStateMachine& stateMachine)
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


		return std::unique_ptr<AnnotationState>(new AnnotationState(std::move(project), stateMachine));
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

			for (auto& kv : m_ActorGuiLayers)
			{
				ImGuiEx::ConstructActorGui(m_AnnotationGuiCtx, kv.second);
			}

			ImGuiEx::EndAnnotationGui(m_AnnotationGuiCtx);

		}
	}

}; // End of namespace app.