 #pragma once
#include "AppState.h"

#include "app/project/OCMProject.h"
#include "app/gui/annotation/timeline/TimelineGui.h"
#include "app/gui/annotation/timeline/TimelineGuiContext.h"

namespace app
{


	// Forwad declare.
	class AppStateMachine;

	class AnnotationState : public AppState
	{

	private:

		/*
		* Indicates that we are currently adding an annotation to the project.
		*/
		bool m_AddAnnotationActive = false;
		/*
		* When set to true, on the next Tick, each of the AddAnnotationLayer layers
		* are removed from the GUI layer stack.
		*/
		bool m_ClearAddAnnotationLayers = false;

		/*
		* Display the overview window for project labels.
		*/
		bool m_DisplayLabelOverviewGui = true;

		/*
		* Display the overlay for adding a label to the project.
		*/
		bool m_DisplayLabelAddOverlay = false;
		/*
		* Display the label for modifying a label.
		*/
		bool m_DisplayLabelModifyOverlay = false;
		/*
		* Index of the label to modify.
		*/
		int32 m_LabelModifyIndex = -1;

		/*
		* GUI context for the annotation gui.
		*/
		ImGuiEx::TimelineGuiCtx m_TimelineGuiCtx;
		/*
		* Stores the GUI layers for each of the actors. Keys
		* correspond to the actor id's, values to the gui
		* stack.
		*/
		std::map<uint32, ImGuiEx::ActorGuiData> m_ActorGuiData;

		/*
		* Annotation project responsible for maintaining and updating the project data accordingly.
		*/
		std::unique_ptr<OCMProject> m_Project;


		/*
		* Setup the media player state. If no MediaPlayerState exists, one is created.
		* For each missing actor, the corresponding media player is loaded. Whenever
		* the media file is missing (cannot be found on disk), the user is prompted to
		* select the right media file for the actor.
		*
		* @returns				True if the MediaPlayerState is properly setup for each
		*						of the actors. False if the media player for at least
		*						one of the actors is missing.
		*/
		static bool SetupMediaPlayerState(OCMProject& project);


		/*
		* Initialize the annotation state with a project.
		*/
		AnnotationState(std::unique_ptr<OCMProject> project);

		/*
		* Sets the menu items for the AnnotationState.
		*/
		void SetMenuItems();

		/*
		* Set up the gui layers for the general project data and for 
		* the actor data.
		*/
		void SetupGuiLayers();

		/*
		* Sets up the GUI layers for an actor.
		*/
		std::vector <std::unique_ptr< ImGuiEx::TimelineGuiLayer >> SetupActorLayers(const OCMActorData& actor);

		/*
		* Removes all gui layers with type T from the gui layer stack.
		*/
		template<typename T>
		void RemoveLayerFromGui();

	public:

		/*
		* Initialize the annotation state with an empty annotation project.
		* @param[in] name					Project name.
		*/
		static std::unique_ptr<AnnotationState> CreateNewProject(string name);
		/*
		* Initializes the annotation state while creating a new annotation project
		* from the given data. The MediaPlayerState is initialized accordingly. 
		* @param[in] createData					The data used for creating the annotation
		*										project.
		* @returns								Nullptr on faillure.
		*/
		static std::unique_ptr<AnnotationState> CreateNewProject(ProjectCreateData createData);
		/*
		* Initialize the annotation state by selecting and loading a
		* project file from disk. The MediaPlayerState is initialized accordingly.
		* @returns						Nullptr on faillure.
		*/
		static std::unique_ptr<AnnotationState> CreateLoadFromDisk();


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

	template<typename T>
	inline void AnnotationState::RemoveLayerFromGui()
	{
		// Remove layer from gui.
		ConstMapKeyRange<uint32, ImGuiEx::ActorGuiData> range{ &m_ActorGuiData };
		for (const uint32& id : range)
		{
			auto it = std::find_if(m_ActorGuiData[id].layers.begin(),
				m_ActorGuiData[id].layers.end(),
				[&](std::unique_ptr<ImGuiEx::TimelineGuiLayer>& layer)
				{
					T* ptr = dynamic_cast<T*>(layer.get());

					return ptr != nullptr;
				});

			// Skip if not the right layer.
			if (it == m_ActorGuiData[id].layers.end()) continue;

			m_ActorGuiData[id].layers.erase(it);
		}
	}

}; // End of namespace app.

