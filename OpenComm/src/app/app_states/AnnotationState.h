#pragma once
#include "AppState.h"
#include "app/project/Project.h"

namespace app
{


	// Forwad declare.
	class AppStateMachine;

	class AnnotationState : public AppState
	{

	private:

		/*
		* Annotation project responsible for maintaining and updating the project data accordingly.
		*/
		std::unique_ptr<Project> m_Project;

		/*
		* Initialize the annotation state with a project.
		*/
		AnnotationState(std::unique_ptr<Project> project, core::Window& window, AppStateMachine& stateMachine);


	public:

		/*
		* Initialize the annotation state with an empty annotation project.
		* @param[in] name					Project name.
		*/
		static std::unique_ptr<AnnotationState> CreateNewProject(string name, core::Window& window, AppStateMachine& stateMachine);
		/*
		* Initializes the annotation state while creating a new annotation project
		* from the given data.
		* @param[in] createData					The data used for creating the annotation
		*										project.
		* @returns								Nullptr on faillure.
		*/
		static std::unique_ptr<AnnotationState> CreateNewProject(ProjectCreateData createData, core::Window& window, AppStateMachine& stateMachine);
		/*
		* Initialize the annotation state by selecting and loading a
		* project file from disk.
		* @returns						Nullptr on faillure.
		*/
		static std::unique_ptr<AnnotationState> CreateLoadFromDisk(core::Window& window, AppStateMachine& stateMachine);


		/*
		* Is called when the app switches to the app state.
		* @param[in, optional] usrPtr			State-specific data.
		*/
		void OnEnable(void* usrPtr = nullptr) override;
		/*
		* Is called when the app switches to a different app-state.
		* @param[in, optional] usrPtr			State-specific data.
		*/
		void OnDisable(void* usrPtr = nullptr) override;

		/*
		* Handles user-input for the state.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		* @returns					True if the state should intercept any user input logic for the lower-level states.
		*/
		bool HandleInput(float64 dt, core::Window& window) override;
		/*
		* State application logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Tick(float64 dt, core::Window& window) override;
		/*
		* State generic drawing logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Draw(float64 dt, core::Window& window) override;
		/*
		* State graphical user interface drawing logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Gui(float64 dt, core::Window& window) override;

	}; // End of class AnnotationState.

}; // End of namespace app.

