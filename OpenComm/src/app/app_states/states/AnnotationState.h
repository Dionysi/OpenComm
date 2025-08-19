#pragma once
#include "AppState.h"

#include "app/project/OCMProject.h"
#include "app/gui/annotation/AnnotationGuiLayer.h"

namespace app
{


	// Forwad declare.
	class AppStateMachine;

	class AnnotationState : public AppState
	{

	private:

		/*
		* GUI context for the annotation gui.
		*/
		ImGuiEx::AnnotationGuiCtx m_AnnotationGuiCtx;
		/*
		* Stores the GUI layers for each of the actors. Keys
		* correspond to the actor id's, values to the gui
		* stack.
		*/
		std::map<uint32, std::vector<std::unique_ptr<ImGuiEx::AnnotationGuiLayer>>> m_ActorGuiLayers;

		/*
		* Annotation project responsible for maintaining and updating the project data accordingly.
		*/
		std::unique_ptr<OCMProject> m_Project;

		/*
		* Initialize the annotation state with a project.
		*/
		AnnotationState(std::unique_ptr<OCMProject> project, AppStateMachine& stateMachine);

		/*
		* Sets the menu items for the AnnotationState.
		*/
		void SetMenuItems();

		/*
		* Sets up the GUI layers for an actor.
		*/
		std::vector <std::unique_ptr< ImGuiEx::AnnotationGuiLayer >> SetupActorLayers(const OCMActorData& actor);

	public:

		/*
		* Initialize the annotation state with an empty annotation project.
		* @param[in] name					Project name.
		*/
		static std::unique_ptr<AnnotationState> CreateNewProject(string name, AppStateMachine& stateMachine);
		/*
		* Initializes the annotation state while creating a new annotation project
		* from the given data.
		* @param[in] createData					The data used for creating the annotation
		*										project.
		* @returns								Nullptr on faillure.
		*/
		static std::unique_ptr<AnnotationState> CreateNewProject(ProjectCreateData createData, AppStateMachine& stateMachine);
		/*
		* Initialize the annotation state by selecting and loading a
		* project file from disk.
		* @returns						Nullptr on faillure.
		*/
		static std::unique_ptr<AnnotationState> CreateLoadFromDisk(AppStateMachine& stateMachine);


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
		bool HandleInput(float64 dt) override;
		/*
		* State application logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Tick(float64 dt) override;
		/*
		* State generic drawing logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Draw(float64 dt) override;
		/*
		* State graphical user interface drawing logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Gui(float64 dt) override;

	}; // End of class AnnotationState.

}; // End of namespace app.

