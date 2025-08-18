#include "AnnotationState.h"
#include "app/utilities/FileDialogUtils.h"

namespace app
{
	AnnotationState::AnnotationState(std::unique_ptr<Project> project, core::Window& window, AppStateMachine& stateMachine)
		: m_Project(std::move(project))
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
	}


	std::unique_ptr<AnnotationState> AnnotationState::CreateNewProject(string name, core::Window& window, AppStateMachine& stateMachine)
	{
		ProjectCreateData createData
		{
			name,		// Project name.
			{}			// Actor create data (empty).
		};

		// Try to create the project.
		return CreateNewProject(createData, window, stateMachine);
	}

	std::unique_ptr<AnnotationState> AnnotationState::CreateNewProject(ProjectCreateData createData, core::Window& window, AppStateMachine& stateMachine)
	{
		// Create new project.
		std::unique_ptr<Project> project = Project::Create(createData);
		
		// If failed to create project return nullptr.
		if (!project)
		{
			return nullptr;
		}

		
		return std::unique_ptr<AnnotationState>(new AnnotationState(std::move(project), window, stateMachine));
	}

	std::unique_ptr<AnnotationState> AnnotationState::CreateLoadFromDisk(core::Window& window, AppStateMachine& stateMachine)
	{
		string path; 

		if (!FileDialogUtils::SelectSingleFileDialog(path, "Project file", {"*.cmm"}))
		{
			// Return faillure when user did not successfully selected a file. 
			return nullptr;
		}

		// Create the project.
		std::unique_ptr<Project> project = Project::Load(path);

		// Return faillure when no project could be created from the selected file.
		if (!project)
		{
			return nullptr;
		}


		return std::unique_ptr<AnnotationState>(new AnnotationState(std::move(project), window, stateMachine));
	}


	void AnnotationState::OnEnable(void* usrPtr)
	{

	}

	void AnnotationState::OnDisable(void* usrPtr)
	{

	}

	bool AnnotationState::HandleInput(float64 dt, core::Window& window)
	{
		return false;
	}

	void AnnotationState::Tick(float64 dt, core::Window& window)
	{

	}

	void AnnotationState::Draw(float64 dt, core::Window& window)
	{

	}

	void AnnotationState::Gui(float64 dt, core::Window& window)
	{

	}

}; // End of namespace app.