#pragma once
#include "AppState.h"

#include <thread>

#include "app/project/OCMProject.h"
#include "app/gui/annotation/timeline/TimelineGui.h"
#include "app/gui/annotation/timeline/TimelineGuiContext.h"

#include "app/gui/annotation/timeline/layers/ScrubberLayer.h"
#include "app/gui/annotation/timeline/layers/AudioWaveLayer.h"
#include "app/gui/annotation/timeline/layers/ThumbnailLayer.h"
#include "app/gui/annotation/timeline/layers/InvisibleScrubberLayer.h"
#include "app/gui/annotation/timeline/layers/AnnotationOverlayLayer.h"
#include "app/gui/annotation/timeline/layers/AddAnnotationLayer.h"


namespace app
{


	class MediaPlayerState;

	class AnnotationState : public AppState
	{

	private:

		// State variables for adding new annotations to the project.

		/*
		* Indicates that we are currently adding an annotation to the project.
		*/
		bool m_AddAnnotationActive = false;
		/*
		* When set to true, on the next Tick, each of the AddAnnotationLayer layers
		* are removed from the GUI layer stack.
		*/
		bool m_ClearAddAnnotationLayers = false;


		// State variables for toggling specific GUI windows.

		/*
		* Display the overview window for project labels.
		*/
		bool m_DisplayLabelOverviewGui = true;


		// Media playback variables.

		/*
		* Indicates whether the timeline tool should always stay focused on the current pts.
		*/
		bool m_AutoFocusMedia = false;
		/*
		* Automatically mute actors whenever the pts does not overlap an annotation.
		*/
		bool m_AutoMuteActors = false;


		// State variables for pop-up states.

		/*
		* Index of the label to modify.
		*/
		int32 m_LabelModifyIndex = -1;
		/*
		* Actor id for which the label change was requested.
		*/
		uint32 m_ActorLabelChangeID = 0;


		// State variables for the timeline tool.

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


		// Multi-frame command cursor pos variable for undoing commands
		// to provide single undo/redo action.

		/*
		* Stores the command cursor position for multi-frame interactions 
		* such that the user can revert back to this state before committing
		* the final state to the project. Shared by volume changing commands 
		* and playback offset changing commands.
		*/
		int64 m_MultiFrameCmndCursorPos = -1;


		/*
		* Annotation project responsible for maintaining and updating the project data accordingly.
		*/
		std::unique_ptr<OCMProject> m_Project;


		/*
		* Setup the media player state after an existing project is loaded from disk.
		* If no MediaPlayerState currently exists, one is created. For each actor we
		* check if any existing media player matches their media player path.
		* (a) Whenever a media player is missing for an actor, the user is prompted to
		* load the corresponding file.
		* (b) Whenever a media player does not match any of the actors, it is removed
		* from the MediaPlayerState.
		*
		* @returns				True if the MediaPlayerState is properly setup for each
		*						of the actors. False if the media player for at least
		*						one of the actors could not be set up.
		*/
		static bool SetupMediaPlayerStateOnLoadProject(OCMProject& project);

		/*
		* Initialize the annotation state with a project.
		* @param[in] project							Initialized OCMProject.
		* @param[in] createActorsFromMedia				Adds actors based on the currently loaded media in the active MediaPlayerState.
		*/
		AnnotationState(std::unique_ptr<OCMProject> project, bool createActorsFromMedia);

		/*
		* Sets the menu items for the AnnotationState.
		*/
		void SetMenuItems();

		/*
		* Constructs empty actors from the currently loaded MediaPlayers.
		*/
		void CreateActorsFromMedia();

		/*
		* Removes all gui layers with type T from the gui layer stack.
		*/
		template<typename T>
		void RemoveLayerFromTimeline();


		// GUI state setup functions.

		/*
		* Setup the context for the timeline tool.
		*/
		void SetupTimelineGuiContext();

		/*
		* Setup the gui state and layers for an actor.
		* @param[in] actorID
		*/
		void SetupActorGuiState(uint32 actorID);

		/*
		* Setup the scrubber layer for an actor
		*/
		std::unique_ptr<ImGuiEx::InvisibleScrubberLayer> SetupActorScrubberLayer(uint32 actorID);
		/*
		* Setup the audio wave visualization layer for an actor.
		*/
		std::unique_ptr<ImGuiEx::AudioWaveLayer> SetupActorAudioWaveLayer(uint32 actorID);
		/*
		* Setup the thumbnail layer for an actor.
		*/
		std::unique_ptr<ImGuiEx::ThumbnailLayer> SetupActorThumbnailLayer(uint32 actorID);
		/*
		* Setup the annotation layer for an actor.
		*/
		std::unique_ptr<ImGuiEx::AnnotationOverlayLayer> SetupActorAnnotationLayer(uint32 actorID);

		/*
		* Prepares the gui state and layers for the project.
		*/
		void SetupProjectGuiState();

		/*
		* Setup the scrubber layer for the project.
		*/
		std::unique_ptr<ImGuiEx::ScrubberLayer> SetupProjectScrubberLayer();
		/*
		* Setup the annotation layer for the project.
		*/
		std::unique_ptr<ImGuiEx::AnnotationOverlayLayer> SetupProjectAnnotationLayer();

		/*
		* Updates the gui state for the media players based on the values stored in the project.
		* It is necessary for this function to exist, because we cannot (yet) track changes due
		* to OCMProject::Revert()/OCMProject::Redo() commands in any of the media player related
		* values, such as GetVolume change, GetMuted state change, or gui-related values such as actor/
		* project name change.
		* In this function we (A) update the ActorGUIData structs according to the internal project
		* state, and (B) update the MediaPlayer values whenever a change is detected between the
		* states. The project state is always leading!
		*/
		void UpdateMediaGuiState();


		// GUI callback functions.

		/*
		* Callback function for when the user toggles muting of a media player.
		*/
		void OnToggleMuteCallback(uint32 actorID);
		/*
		* Callback function for when the user toggles muting of the other media players.
		*/
		void OnToggleMuteOthersCallback(uint32 actorID);
		/*
		* Callback function for when the user toggles the displaying of thumbnails.
		*/
		void OnToggleThumbnailsCallback(uint32 actorID);
		/*
		* Callback function for when the user toggles the displaying of the video player.
		*/
		void OnToggleVideoPlayerCallback(uint32 actorID);

		/*
		* Callback function for when the user changes the GetVolume through the gui.
		*/
		void OnVolumeChangeCallback(uint32 actorID, float32 volume);
		/*
		* Callback function for when the user finishes their GetVolume change interaction.
		*/
		void OnVolumeChangeEndCallback(uint32 actorID, float32 volume);

		/*
		* Callback function for when the user interacts with the offset change gui.
		* @param[in] actorID				Unique actor identifier.
		* @param[in] delta					Offset delta in milliseconds.
		* @returns							Updated playback offset in milliseconds.
		*/
		int64 OnPlaybackOffsetChangeCallback(uint32 actorID, int64 delta);
		/*
		* Callback function for when the user finishes interacting with the offset change gui.
		* @param[in] actorID				Unique actor identifier.
		* @param[in] delta					Offset delta in milliseconds.
		* @returns							Updated playback offset in milliseconds.
		*/
		int64 OnPlaybackOffsetChangeEndCallback(uint32 actorID, int64 delta);


		/*
		* Callback function for when the user presses the label of an
		* actor in the timeline gui.
		*/
		void OnActorLabelChangeCallback(uint32 actorID);

		/*
		* Callback function for muting all media players.
		*/
		void OnToggleMuteAllCallback();

		/*
		* Callback function for when the user "seeks" in the
		* timeline, but we do not actually want to seek in
		* the media players.
		*/
		void OnNoSeekCallback(int64 pts);
		/*
		* Callback function for when the user "seeks" in the
		* timeline, and we do want to seek in the media players.
		*/
		void OnSeekCallback(int64 pts);

		/*
		* Callback function for when the user changes an annotation start/end.
		*/
		void OnAnnotationChangeCallback(ObjectIdentifier identifier, int64 start, int64 end);
		/*
		* User stopped changing an annotation's start and end. Commit the changes to the project.
		*/
		void OnAnnotationChangeEndCallback(ObjectIdentifier identifier, int64 start, int64 end);

		/*
		* Callback function for when the user toggles the selected state for an annotation.
		*/
		void OnToggleSelectedCallback(ObjectIdentifier identifier);
		/*
		* Callback function for when the user performs a bulk-selection action.
		*/
		void OnBulkSelectCallback(std::vector<ObjectIdentifier> ids);

		/*
		* Callback function for when the user adds an annotation to the project through the GUI.
		* @param[in] actorID				Unique actor identifier.
		* @param[in] start					Start of annotation in ms.
		* @param[in] end					End of annotation in ms.
		*/
		void OnAnnotationAddCallback(uint32 actorID, int64 start, int64 end);


		/*
		* Callback function for when an actor is added to the project.
		* @param[in] actorID					Unique actor identfier.
		* @param[in] mediaPath					Path to the corresponding media file.
		* @param[out] mediaPlayerID				Unique media player identifier.
		*/
		bool OnActorAddCallback(uint32 actorID, string mediaPath, uint32& mediaPlayerID);
		/*
		* Callback function for when an actor is removed from the project.
		* @param[in] actorID					Unique actor identfier.
		* @param[in] mediaPlayerID				Unique media player identifier.
		*/
		bool OnActorRemoveCallback(uint32 actorID, uint32 mediaPlayerID);

		/*
		* Merges the selected annotations.
		*/
		void MergeSelectedAnnotations();


		// Actor related functions.

		/*
		* Add a new actor to the project by loading any media file from disk.
		*/
		void AddActor();
		/*
		* Remove an actor from the project.
		*/
		void RemoveActor(uint32 actorID);


		// Helpers.

		/*
		* Retrieve the media player state from the state machine.
		*/
		static MediaPlayerState* RetrieveMediaPlayerState();

		/*
		* Unloads the project and switches to default state.
		*/
		void UnloadProject();

		/*
		* Prepare the state for adding an annotation to the project.
		* @param[in] keyframe				Indicates if we add a keyframe annotation.
		*/
		void SetupAddAnnotationState(bool keyframe);


		// GUI.
		
		/*
		* Construct the window for displaying the overview for the project labels.
		*/
		void LabelOverviewGui();

	protected:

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

	public:

		/*
		* Initialize the annotation state with an empty annotation project.
		* @param[in] name					Project name.
		*/
		static std::unique_ptr<AnnotationState> CreateNewProject(string name);
		/*
		* Initialize the annotation state by selecting and loading a
		* project file from disk. The MediaPlayerState is initialized accordingly.
		* @returns						Nullptr on faillure.
		*/
		static std::unique_ptr<AnnotationState> LoadFromDisk();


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
	inline void AnnotationState::RemoveLayerFromTimeline()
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

