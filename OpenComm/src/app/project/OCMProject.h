#pragma once
#include "types.h"
#include <vector>
#include "OCMProjectData.h"
#include "OCMProjectCommands.h"
#include "app/utilities/IteratorUtils.h"


namespace app
{

	class OCMProject
	{

	private:

		/*
		* Indicates if the project contains any unsaved changes.
		*/
		bool m_Dirty = false;

		/*
		* Represents the data that is stored for a project.
		*/
		OCMProjectData m_ProjectData;

		/*
		* Construct a project from project data.
		* Internal function only.
		*/
		OCMProject(OCMProjectData data);

		/*
		* Used to provide actors with their unique id's.
		* This counter can only increase for a project. For
		* example, for a project with 4 actors, id's 1 to
		* 4 are distributed. The actor with id 1 is removed.
		* When a new actor is being added to the project,
		* this actor is assigned ID number 5.
		*
		* We do this do ensure that relational annotations
		* are always corresponding to the right actors.
		*/
		uint32 m_NextActorID = 1;
		/*
		* Used to provide annotations with their unique id's. 
		* This counter can only increase for a project. For
		* example, please refer to the comment for m_NextActorID
		* member.
		*/
		uint32 m_NextItemID = 1;

		/*
		* Stack of actions that were performed and/or undone.
		*/
		std::vector<std::unique_ptr<Command>> m_CommandStack;
		/*
		* Action cursor indicating how many previously performed actions
		* live on the action stack. If the size of the action-stack is
		* greater than the value of the action cursor, it means that these
		* are actions that were previously reverted. These can be redone
		* as long as no new actions are performed by the user.
		*/
		uint64 m_CommandCursor = 0;
		/*
		* Maintains the position to the last saved command. 
		* Whenever this cursor == UINT64_MAX, it indicates that 
		* changes were reverted past the saved command cursor 
		* since the last save. Any call to OCMProject::Save 
		* requires a  "clean" save, fully overwriting the save 
		* file with the current data.
		* 
		* Whenever this value < m_CommandCursor, it indicates 
		* that only the changes from the saved command cursor 
		* up to the command cursor are untracked. We can simply 
		* update the save file with the changes in the stack.
		*/
		uint64 m_SavedCommandCursor = 0;

		/*
		* Indicates that we are currently making "mock" changes to
		* the project that are later either discarded or commited
		* to the project.
		*/
		bool m_TrackMockChanges = false;
		/*
		* Saves the state of the command cursor from the first time that
		* the user called the "StartMock()" function.
		*/
		uint64 m_MockCommandCursor = 0;

		/*
		* Save file path for the project.
		*/
		string m_SaveFile = string("");


		/*
		* Adds a new command to the action stack, trims the stack accordingly,
		* and updates the action cursor.
		*/
		bool ApplyCommand(std::unique_ptr<Command> command);

		/*
		* Revert a single command on the command stack.
		*/
		bool RevertSingleCommand();
		/*
		* Redo a single command on the command stack.
		*/
		bool RedoSingleCommand();

		/*
		* Revert the commands in a command chain. 
		*/
		bool RevertCommandChain();
		/*
		* Redo the commands in a command chain.
		*/
		bool RedoCommandChain();

		/*
		* Checks if the label exists in the project.
		*/
		bool LabelExists(string label);

		/*
		* Serializes the project data and returns it as a string.
		* Currently, we use nlohmann's JSON library to convert
		* the project data to JSON and then write it to disk.
		* 
		* Repo: https://github.com/nlohmann/json. 
		*/
		string SerializeProject();

		/*
		* Find the annotation in the list whose start is closest to s and bigger than s.
		* @param[in] s				Time in milliseconds to compare annotations to.
		* @param[in] offset			Playback offset used for correct comparing of annotations.
		* @param[in] others			Annotations sorted on Annotation::start.
		* @param[out] idOut			ID of the closest annotation.
		* @returns					False if none found.
		*/
		bool FindNextAnnotation(int64 s, int64 offset, const std::vector<Annotation>& others, uint32& idOut) const;
		/*
		* Find the annotation in the list whose start is closest to s and smaller than s.
		* @param[in] s				Time in milliseconds to compare annotations to.
		* @param[in] offset			Playback offset used for correct comparing of annotations.
		* @param[in] others			Annotations sorted on Annotation::start.
		* @param[out] idOut			ID of the closest annotation.
		* @returns					False if none found.
		*/
		bool FindPreviousAnnotation(int64 s, int64 offset, const std::vector<Annotation>& others, uint32& idOut) const;

	public:

		/* Project creation functions. */

		/*
		* Constructs an empty project.
		* @param[in] project name
		*/
		static std::unique_ptr<OCMProject> CreateEmpty(string projectName);
		/*
		* Constructs a project from a file. Whenever
		* the function fails, e.g. due to invalid file,
		* a nullptr is returned.
		* @param[in] path			Path to a valid project file.
		*/
		static std::unique_ptr<OCMProject> Load(string path);

		/*
		* Free's any allocated resources of the Project. Prompts the
		* user to save any unsaved changes to disk.
		*/
		~OCMProject();


		/* Project manipulation functions. */

		/*
		* Add a new annotation to the project. Whenever the label of the annotation does not yet exist
		* in the project, it is added to the project as well. 
		* 
		* @param[in] actorID				Unique identifier for the actor. Pass 0 to add the annotation
		*									for the project instead.
		* @param[in] annotation				The annotation that should be added to the project.
		* @param[out] annotationID			The unique identifier that is assigned to the annotation.
		* @returns							True if the annotation was added to the project.
		*/
		bool AddAnnotation(uint32 actorID, Annotation annotation, uint32& annotationID);
		/*
		* Delete an annotation from the project.
		* @param[in] identifier				ObjectIdentifier for identifying the keyframe annotation.
		*									Pass 0 as the actorID to remove an item from the project's
		*									annotations.
		* @param[out] annotation			The annotation that was deleted from the project.
		* @returns							True if the annotation was successfully removed from the 
		*									project.
		*									False if the annotation could not be found.
		*/
		bool DeleteAnnotation(ObjectIdentifier identifier, Annotation& annotation);

		/*
		* Deletes all currently selected annotations from the project.
		* @returns					False if any of the selected annotations could not be found, 
		*							or if there are currently none selected.
		*/
		bool DeleteSelectedAnnotations();

		/*
		* Set the label for an annotation. Whenever the label does not yet exist in the project
		* it is automatically added.
		* @param[in] identifier				ObjectIdentifier for identifying the keyframe annotation.
		*									Pass 0 for the actorID to search in the project's annotations.
		* @param[in] label					The label to set for the annotation. 
		* @returns							True if the label was successfully added for the annotation.
		*									False if the annotation could not be found, or if the label
		*									of the annotation was the same as the label pased to the call.
		*/
		bool SetAnnotationLabel(ObjectIdentifier identifier, string label);
		/*
		* Set the description for an annotation.
		* @param[in] identifier				ObjectIdentifier for identifying the annotation.
		*									Pass 0 for the actorID to search in the project's annotations.
		* @param[in] description			The description to set for the annotation.
		* @returns							True if the description was successfully added for the annotation.
		*									False if the annotation could not be found, or if the description
		*									of the annotation was the same as the description pased to the call.
		*/
		bool SetAnnotationDescription(ObjectIdentifier identifier, string description);

		/*
		* Adjust the timings for an annotation.
		* @param[in] identifier				ObjectIdentifier for identifying the annotation.
		*									Pass 0 for the actorID to search in the project's annotations.
		* @param[in] start					New start in ms for the annotation in "local" time (ignoring 
		*									the actor's playback offset).
		* @param[in] end					New end in ms for the annotation in "local" time (ignoring 
		*									the actor's playback offset).
		* @returns							True if the timings were successfully adjusted.
		*									False if the annotation could not be found, or the timings
		*									were the same as the original timings.
		*/
		bool AdjustAnnotationStartEnd(ObjectIdentifier identifier, int64 start, int64 end);


		/*
		* Set the label for an actor.
		* @param[in] actorID			Unique actor identifier.
		* @param[in] label				New label for the actor.
		* @returns						True if the label was succesfully updated. False if the
		*								actor could not be found, or if the label is the same as
		*								the current actor label.
		*/
		bool SetActorLabel(uint32 actorID, string label);
		/*
		* Set the media path for an actor.
		* @param[in] actorID			Unique actor identifier.
		* @param[in] path				New media path for the actor.
		* @returns						True if the media path was succesfully updated. False if the
		*								actor could not be found, or if the media path is the same as
		*								the current media path.
		*/
		bool SetActorMediaPath(uint32 actorID, string path);
		/*
		* Set the media player identifier for an actor.
		* @param[in] actorID				Unique actor identifier.
		* @param[in] mediaPlayerID			Unique media player identifier.
		* @returns							True if the media player id was succesfully updated. False if the
		*									actor could not be found, or if the media player id is the same as
		*									the current media player id.
		*/
		bool SetActorMediaPlayerID(uint32 actorID, uint32 mediaPlayerID);

		/*
		* Set the name for the project.
		* @param[in] projectName				New name for the project.
		* @returns								True if the project name was adjusted.
		*										False if the project name is the same as the
		*										current project name.
		*/
		bool SetProjectName(string projectName);

		/*
		* Add a new label to the project. If the new label already exists, the label is post-fixed
		* with a number. For example, if newLabel is set to "new" and this label already
		* exists, the label "new-0" is added. If "new-0" also existed, "new-1" is added, etc.
		* Sets default color for the label.
		* @param[in] label			New label.
		* @returns					True if the label was added to the project.
		*							False if the label already existed in the project.
		*/
		bool AddLabel(string& label);
		/*
		* Add a new label to the project. If the new label already exists, the label is post-fixed
		* with a number. For example, if newLabel is set to "new" and this label already
		* exists, the label "new-0" is added. If "new-0" also existed, "new-1" is added, etc.
		* @param[in] label			New label.
		* @param[in] color			Color associated with the label.
		* @returns					True if the label was added to the project.
		*							False if the label already existed in the project.
		*/
		bool AddLabel(string& label, uint32 color);

		/*
		* Remove the label from the project. The removed label is also removed from
		* any of the annotation in the project.
		* @param[in] label			Label to be removed from the project.
		* @returns					True if the label was removed from the project.
		*							False if the label does not exist in the project.
		*/
		bool RemoveLabel(string label);
		/*
		* Rename an existing label. All annotations with the old label are automatically
		* renamed to the new label. If the new label already exists, the label is post-fixed
		* with a number. For example, if newLabel is set to "new" and this label already
		* exists, the label "new-0" is added. If "new-0" also existed, "new-1" is added, etc.
		*
		* @param[in] oldLabel		Old label to be renamed.
		* @param[in] newLabel		New label.
		* @returns					True if the old label was renamed to the new label.
		*							False if the oldLabel does not exist.
		*/
		bool RenameLabel(string oldLabel, string& newLabel);
		/*
		* Change the color for an existing label.
		*/
		bool ChangeLabelColor(string label, uint32 newColor);

		/*
		* Move label from position a to position b in the project data.
		*/
		bool MoveLabel(int32 a, int32 b);


		/*
		* Toggles the selection of an item. Selects the item
		* when not selected. Deselects if already selected.
		* @param[in] identifier				Item identifier.
		* @returns							True if item is now selected, false otherwise.
		*/
		bool ToggleSelectItem(ObjectIdentifier identifier);
		/*
		* Deselects all currently selected items. 
		*/
		void DeselectAllItems();

		/*
		* Change the project name to the new name.
		*/
		bool ChangeProjectName(string name);
		/*
		* Change the name for an actor.
		*/
		bool ChangeActorName(uint32 actorID, string name);

		/*
		* Add an actor to the project.
		* @param[in] createData				Data used for creating the actor. MediaPlayerID is set by the callback function.
		* @param[in] onActorAdd				Callback function for when the actor is being added to the project. This callback
		*									function is responsible for creating the media player for the actor as well as 
		*									preparing any other gui-related states, and setting the media player id. Whenever
		*									this callback returns false, it is assumed that something went wrong and the actor
		*									add command is aborted.
		* @param[in] onActorRemove			Callback function for when the actor is being removed from the project. This callback
		*									is responsible for removing any state related to the actor. Only when this function
		*									returns true, is the actor removed from the project.
		*/
		bool AddActor(ActorCreateData createData, ACTOR_ADD_CALLBACK onActorAdd, ACTOR_REMOVE_CALLBACK onActorRemove);
		/*
		* Removes an actor from the project.
		* @param[in] actorID				Unique actor identifier.
		* @param[in] onActorAdd				Callback function for when the actor is being added to the project (revert). 
		*									This callback is responsible for re-creating the media player as well as
		*									preparing any other gui-related states, and setting the media player id. Whenever
		*									this callback returns false, it is assumed that something went wrong and the actor
		*									add command is aborted.
		* @param[in] onActorRemove			Callback function for when the actor is being removed from the project. This callback
		*									is responsible for removing any state related to the actor. Only when this function
		*									returns true, is the actor removed from the project.
		*/
		bool RemoveActor(uint32 actorID, ACTOR_ADD_CALLBACK onActorAdd, ACTOR_REMOVE_CALLBACK onActorRemove);

		/*
		* Change the GetVolume in the project data.
		* @param[in] actorID			Actor for which we should make the GetVolume change. Pass 0 to make the 
		*								change for the project (master GetVolume). 
		* @param[in] GetVolume				New GetVolume value.
		* @returns						True if GetVolume was changed successfully. False if actor could not be found.
		*/
		bool ChangeVolume(uint32 actorID, float32 volume);
		/*
		* Toggle the GetMuted state for the actor.
		* @param[in] actorID				Actor identifier.
		*/
		bool ToggleMute(uint32 actorID);
		/*
		* Adjust the playback offset for an actor.
		*/
		bool AdjustPlaybackOffset(uint32 actorID, int64 playbackOffset);

		/*
		* Merge annotations into one. Descriptions are combined, separated by spaces.
		* The first non-default label of the first annotation is prioritized.
		* @param[in] actorID					Merge segments only for the given actor ID.
		* @param[in] identifiers				Identifiers of annotations to merge.
		* @param[out] annotationID				Unique annotation id for the merged segment.
		* @returns								True if all segments are merged into one
		*										AND if all segments belonged to the actorID
		*										AND if all segments corresponding to the
		*										identifiers were deleted.
		*/
		bool MergeAnnotations(uint32 actorID, std::vector<ObjectIdentifier> identifiers, uint32& annotationID);

		/*
		* Retrieve if the item is selected.
		*/
		bool IsItemSelected(ObjectIdentifier identifier);

		/* Command history. */

		/*
		* Start a command chain to revert/redo multiple commands through
		* one RevertCommand/RedoCommand function call. Follow this
		* function call with one or multiple actions. Finally call
		* EndCommandChain() to finish the command chain.
		* @returns				True if the command chain start was
		*						successfully pushed to the command stack.
		*/
		bool StartCommandChain();
		/*
		* Indicate the end of a command chain. Each EndCommandChain
		* should be accompanied by one StartCommandChain call.
		* @returns				True if the command chain end was
		*						successfully pushed to the command stack.
		*/
		bool EndCommandChain();

		/*
		* Revert the previous command on the command stack.
		*/
		bool RevertCommand();
		/*
		* Redo previously undone command.
		*/
		bool RedoCommand();

		/*
		* Retrieve the command cursor position. Can be used in combination with 
		* ClearStateToCursor(uint64) to revert the project command state to the given
		* cursor position. This function is designed to track changes when chaining
		* multiple commands together using the StartCommandChain()/EndCommandChain()
		* functions where intermediate function calls may fail, invalidating the command
		* chain. In this case the user can revert the project state to right before the
		* StartCommandChain() call.
		*/
		uint64 GetCommandCursor();
		/*
		* Reverts and deletes all changes up to the cursor position. This function can
		* be used in combination with the StartMock() function to track changes to 
		* potentially undo.
		*/
		void ClearStateToCursor(uint64 commandCursorPos);

		/*
		* Clears the command stack history. 
		* *IMPORTANT* it is not possible to revert or redo
		* any previous command after calling this function.
		* Use with caution.
		*/
		void ClearHistory();

		/* Project save. */


		/*
		* Check if the project has any unsaved changes.
		*/
		bool IsDirty() const;

		/*
		* Save project to the save file. Whenever no save file
		* is assigned to the project it triggers a select save
		* file dialog.
		* @returns			True on successfully saving the project to disk.
		*/
		bool Save();
		/*
		* Select a save file through a file dialog and
		* save the project to disk. On success, the
		* selected save file is the default save file
		* to which the Save() function tries to write to.
		*
		* @returns			True on successfully saving the project to disk.
		*/
		bool SaveAs();



		/* Iterators and data access. */
		
		// Iterate over the actors in the project.
		MapRange<uint32, OCMActorData>				Actors();
		ConstMapRange<uint32, OCMActorData>			Actors() const;

		// Iterate over the actor ID's.
		ConstMapKeyRange<uint32, OCMActorData>		ActorIDs() const;

		// Iterate over the available labels in the project.
		VectorRange<string>							Labels();
		ConstVectorRange<string>					Labels() const;

		// Iterate over the available label colors in the project.
		MapRange<string, uint32>					LabelColors();
		ConstMapRange<string, uint32>				LabelColors() const;

		// Iterate over the project's annotations.
		VectorRange<Annotation>						Annotations();
		ConstVectorRange<Annotation>				Annotations() const;

		// Iterate over the project's selected items.
		VectorRange<ObjectIdentifier>				SelectedItems();
		ConstVectorRange<ObjectIdentifier>			SelectedItems() const;

		/*
		* Retrieve the identifiers of the selected objects.
		*/
		const std::vector<ObjectIdentifier>& GetSelectedItems() const;

		/*
		* Retrieve the annotation for the project.
		*/
		const std::vector<Annotation>& projectAnnotations() const;

		/*
		* Retrieve the project name.
		*/
		const string& projectName() const;
		/*
		* Retrieve the data for an actor if it exists.
		* @param[in] id				Unique actor id.
		* @returns					A const pointer to the actor data.
		*							Nullptr if the actor does not exist.
		*/
		const OCMActorData* FindActor(uint32 id) const;
		/*
		* Find an actor by its label.
		*/
		const OCMActorData* FindActor(string label) const;

		/*
		* Retrieve the project labels.
		*/
		const std::vector<string>& labels() const;
		/*
		* Retrieve the project label colors.
		*/
		const std::map<string, uint32>& labelColors() const;

		/*
		* Retrieve the project (master) GetVolume.
		*/
		const float32 masterVolume() const;

		/*
		* Retrieves the  annotation for the given identifier.
		* @param[in] identifier				Annotation identifier.
		* @returns							Pointer to the annotation. Nullptr if not existing.
		*/
		const Annotation* FindAnnotation(ObjectIdentifier identifier) const;
		/*
		* Finds the "first" annotation in the project - the annotation with
		* smallest start value. 
		* @param[out] idOut				Annotation identifier of the first annotation in the project.
		* @returns						False if no annotations in the project.
		*/
		bool FindFirstAnnotation(ObjectIdentifier& idOut) const;
		/*
		* Finds the "last" annotation in the project - the annotation with
		* largest start value.
		* @param[out] idOut				Annotation identifier of the first annotation in the project.
		* @returns						False if no annotations in the project.
		*/
		bool FindLastAnnotation(ObjectIdentifier& idOut) const;

		/*
		* Find the closest annotation in the project whose start is greater than the current.
		* @param[in] current					Current annotation.
		* @param[out] out						Next annotation.
		* @returns								False if the current annotation was the latest.
		*/
		bool FindNextAnnotation(ObjectIdentifier current, ObjectIdentifier& out) const;
		/*
		* Find the closest annotation for the actor whose start is greater than the current.
		* @param[in] current					Current annotation.
		* @param[in] actorID				Id of the actor whose annotations are searched.
		* @param[out] out						Next annotation.
		* @returns								False if the current annotation was the latest.
		*/
		bool FindNextAnnotation(ObjectIdentifier current, uint32 actorID, ObjectIdentifier& out) const;

		/*
		* Find the closest annotation in the project whose start is smaller than the current.
		* @param[in] current				Current annotation.
		* @param[out] out					Previous annotation.
		* @returns							False if the current annotation was the first.
		*/
		bool FindPreviousAnnotation(ObjectIdentifier current, ObjectIdentifier& out) const;
		/*
		* Find the closest annotation for the actor whose start is smaller than the current.
		* @param[in] current				Current annotation.
		* @param[in] actorID				Id of the actor whose annotations are searched.
		* @param[out] out					Previous annotation.
		* @returns							False if the current annotation was the first.
		*/
		bool FindPreviousAnnotation(ObjectIdentifier current, uint32 actorID, ObjectIdentifier& out) const;

	}; // End of class Project.

}; // End of namespace app.


