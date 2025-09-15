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
		* since the last save. A call to OCMProject::Save(As) 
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
		* Retrieve if the item is selected.
		*/
		bool IsItemSelected(ObjectIdentifier identifier);

	public:

		/* Project creation functions. */

		/*
		* Constructs an empty Project.
		* @param[in] createData				Creation data.
		*/
		static std::unique_ptr<OCMProject> Create(ProjectCreateData createData);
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
		* Add a new keyframe annotation for the actor.
		* @param[in] actorID				Unique identifier for the actor.
		* @param[in] annotation				The annotation that should be added to the project.
		*									If the label set for the annotation does not currently
		*									exist in the project, it is added to the project.
		* @param[out] id					The keyframe annotation identifier.
		* @returns							True if the keyframe annotation was added to the project.
		*									False if the actor could not be located.
		*/
		bool AddKeyframeAnnotation(uint32 actorID, KeyframeAnnotation annotation, uint32& id);
		/*
		* Add a new timespan annotation for the actor.
		* @param[in] actorID				Unique identifier for the actor.
		* @param[in] annotation				The annotation that should be added to the project.
		*									If the label set for the annotation does not currently
		*									exist in the project, it is added to the project.
		* @param[out] id					The timespan annotation identifier.
		* @returns							True if the timespan annotation was added to the project.
		*									False if the actor could not be located.
		*/
		bool AddTimespanAnnotation(uint32 actorID, TimespanAnnotation annotation, uint32& id);
		/*
		* Add a new speech segment for the actor.
		* @param[in] actorID				Unique identifier for the actor.
		* @param[in] segment				The speech segment that should be added to the project.
		* @param[out] id					The speech segment identifier.
		* @returns							True if the speech segment was added to the project.
		*									False if the actor could not be located.
		*/
		bool AddSpeechSegment(uint32 actorID, SpeechSegment segment, uint32& id);

		/*
		* Delete a keyframe annotation.
		* @param[in] identifier				ObjectIdentifier for identifying the keyframe annotation.
		* @param[out] annotation			The keyframe annotation that was deleted from the project.
		* @returns							True if the keyframe annotation was successfully removed
		*									from the project.
		*									False if the annotation could not be found.
		*/
		bool DeleteKeyframeAnnotation(ObjectIdentifier identifier, KeyframeAnnotation& annotation);
		/*
		* Delete a timespan annotation.
		* @param[in] identifier				ObjectIdentifier for identifying the timespan annotation.
		* @param[out] annotation			The timespan annotation that was deleted from the project.
		* @returns							True if the timespan annotation was successfully removed
		*									from the project.
		*									False if the annotation could not be found.
		*/
		bool DeleteTimespanAnnotation(ObjectIdentifier identifier, TimespanAnnotation& annotation);
		/*
		* Delete a speech segment.
		* @param[in] identifier				ObjectIdentifier for identifying the speech segment.
		* @param[out] segment				The speech segment that was deleted from the project.
		* @returns							True if the speech segment was successfully removed
		*									from the project.
		*									False if the speech segment could not be found.
		*/
		bool DeleteSpeechSegment(ObjectIdentifier identifier, SpeechSegment& segment);

		/*
		* Deletes an item (either keyframe annotation, timespan annotation or speech segment) from 
		* the project.
		* @param[in] identifier				Identifies the object to delete.
		* @returns							True if the item was successfully removed.
		*									False if the item could not be found.
		*/
		bool DeleteItem(ObjectIdentifier identifier);


		/*
		* Set the label for a keyframe annotation.
		* @param[in] identifier				ObjectIdentifier for identifying the keyframe annotation.
		* @param[in] label					The label to set for the keyframe annotation. If the label
		*									does not currently exist in the project, it is added.
		* @returns							True if the label was successfully added for the annotation.
		*									False if the annotation could not be found, or if the label
		*									of the annotation was the same as the label pased to the call.
		*/
		bool SetKeyframeLabel(ObjectIdentifier identifier, string label);
		/*
		* Set the label for a timespan annotation.
		* @param[in] identifier				ObjectIdentifier for identifying the timespan annotation.
		* @param[in] label					The label to set for the timespan annotation. If the label
		*									does not currently exist in the project, it is added.
		* @returns							True if the label was successfully added for the annotation.
		*									False if the annotation could not be found, or if the label
		*									of the annotation was the same as the label pased to the call.
		*/
		bool SetTimespanLabel(ObjectIdentifier identifier, string label);

		/*
		* Set the label for an item in the project (either keyframe annotation or timespan annotation).
		* @param[in] identifier				ObjectIdentifier for identifying the item.
		* @param[in] label					The label to set for the item . If the label does not currently 
		*									exist in the project, it is added.
		* @returns							True if the label was successfully added for the item.
		*									False if the item could not be found, or if the label
		*									of the item was the same as the label pased to the call.
		*/
		bool SetItemLabel(ObjectIdentifier identifier, string label);


		/*
		* Set the description for a keyframe annotation.
		* @param[in] identifier				ObjectIdentifier for identifying the keyframe annotation.
		* @param[in] description			The description to set for the keyframe annotation.
		* @returns							True if the description was successfully added for the annotation.
		*									False if the annotation could not be found, or if the description
		*									of the annotation was the same as the description pased to the call.
		*/
		bool SetKeyframeDescription(ObjectIdentifier identifier, string description);
		/*
		* Set the description for a timespan annotation.
		* @param[in] identifier				ObjectIdentifier for identifying the timespan annotation.
		* @param[in] description			The description to set for the timespan annotation.
		* @returns							True if the description was successfully added for the annotation.
		*									False if the annotation could not be found, or if the description
		*									of the annotation was the same as the description pased to the call.
		*/
		bool SetTimespanDescription(ObjectIdentifier identifier, string description);

		/*
		* Set the description for an item
		* @param[in] identifier				ObjectIdentifier for identifying the item.
		* @param[in] description			The description to set for the item.
		* @returns							True if the description was successfully added for the item.
		*									False if the item could not be found, or if the description
		*									of the item was the same as the description pased to the call.
		*/
		bool SetItemDescription(ObjectIdentifier identifier, string description);


		/*
		* Set the text for a speech segment.
		* @param[in] text					The text to set for the speech segment.
		* @returns							True if the text was successfully added for the speech segment.
		*									False if the speech segment could not be found, or if the text
		*									of the speech segment was the same as the text pased to the call.
		*/
		bool SetSpeechSegmentText(ObjectIdentifier identifier, string text);


		/*
		* Adjust the timestamp for a keyframe annotation.
		* @param[in] identifier				ObjectIdentifier for identifying the keyframe annotation.
		* @param[in] timestamp				The new timestamp in ms for the keyframe annotation.
		* @returns							True if the timestamp was successfully adjusted.
		*									False if the annotation could not be found, or if the
		*									timestamp is the same as the old timestamp.
		*/
		bool AdjustKeyframeTimestamp(ObjectIdentifier identifier, int64 timestamp);
		/*
		* Adjust the timestamp for a keyframe annotation.
		* @param[in] identifier				ObjectIdentifier for identifying the timespan annotation.
		* @param[in] start					The new start in ms for the timespan annotation.
		* @param[in] end					The new end in ms for the timespan annotation.
		* @returns							True if the start and/or end was successfully adjusted.
		*									False if the annotation could not be found, or if the
		*									start and end were the same as the old start and end.
		*/
		bool AdjustTimespanStartEnd(ObjectIdentifier identifier, int64 start, int64 end);
		/*
		* Adjust the timestamp for a speech segment.
		* @param[in] identifier				ObjectIdentifier for identifying the speech segment.
		* @param[in] start					The new start in ms for the speech segment.
		* @param[in] end					The new end in ms for the speech segment.
		* @returns							True if the start and/or end was successfully adjusted.
		*									False if the speech segment could not be found, or if the
		*									start and end were the same as the old start and end.
		*/
		bool AdjustSpeechSegmentStartEnd(ObjectIdentifier identifier, int64 start, int64 end);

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
		* @param[in] label			New label.
		* @returns					True if the label was added to the project.
		*							False if the label already existed in the project.
		*/
		bool AddLabel(string& label);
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
		* Swap two label positions in the project with one another.
		* A user may want to perform this operation because it 
		* determines the hotkey for setting a label to any of the 
		* items in the timeline.
		* @param[in] a			
		* @param[in] b			
		* @returns				True on successfully swapping label a and b.
		*/
		bool SwapLabels(string a, string b);
		/*
		* Swap two label positions in the project with one another.
		* A user may want to perform this operation because it
		* determines the hotkey for setting a label to any of the
		* items in the timeline.
		* @param[in] a			Index of label a.
		* @param[in] b			Index of label b.
		* @returns				True on successfully swapping label a and b.
		*/
		bool SwapLabels(int32 a, int32 b);

		/*
		* Toggles the selection of an item. Selects the item
		* when not selected. Deselects if already selected.
		* @param[in] identifier				Item identifier.
		* @returns							True if item is now selected, false otherwise.
		*/
		bool ToggleSelectItem(ObjectIdentifier identifier);

		/*
		* Move label from position a to position b in the project data.
		*/
		bool MoveLabel(int32 a, int32 b);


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
		* Start tracking mock changes. Saves the command cursor state.
		*/
		void StartMock();
		/*
		* Revert all mock changes and stop tracking mock changes.
		*/
		void ClearMock();
		/*
		* Commit all mock changes to the project and stop tracking mock changes.
		*/
		void CommitMock();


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

		// Iterate over the available labels in the project.
		VectorRange<string>							Labels();
		ConstVectorRange<string>					Labels() const;

		// Iterate over the project's keyframe annotations.
		VectorRange<KeyframeAnnotation>				KeyframeAnnotations();
		ConstVectorRange<KeyframeAnnotation>		KeyframeAnnotations() const;

		// Iterate over the project's timespan annotations.
		VectorRange<TimespanAnnotation>				TimespanAnnotations();
		ConstVectorRange<TimespanAnnotation>		TimespanAnnotations() const;

		// Iterate over the project's speech segments.
		VectorRange<SpeechSegment>					SpeechSegments();
		ConstVectorRange<SpeechSegment>				SpeechSegments() const;


		// Iterate over the project's selected items.
		VectorRange<ObjectIdentifier>				SelectedItems();
		ConstVectorRange<ObjectIdentifier>			SelectedItems() const;

		/*
		* Retrieve the identifiers of the selected objects.
		*/
		const std::vector<ObjectIdentifier>& GetSelectedItems() const;

		/*
		* Retrieve the project name.
		*/
		const string& ProjectName() const;
		/*
		* Retrieve the data for an actor if it exists.
		* @param[in] id				Unique actor id.
		* @returns					A const pointer to the actor data.
		*							Nullptr if the actor does not exist.
		*/
		const OCMActorData* GetActor(uint32 id) const;
		/*
		* Retrieve the project labels.
		*/
		const std::vector<string>& GetLabels() const;

		/*
		* Retrieves the keyframe annotation for the given identifier.
		* @param[in] identifier				Annotation identifier.
		* @returns							Pointer to the keyframe. Nullptr if not existing.
		*/
		const KeyframeAnnotation* FindKeyframeAnnotation(ObjectIdentifier identifier) const;
		/*
		* Retrieves the timespan annotation for the given identifier.
		* @param[in] identifier				Annotation identifier.
		* @returns							Pointer to the timespan. Nullptr if not existing.
		*/
		const TimespanAnnotation* FindTimespanAnnotation(ObjectIdentifier identifier) const;
		/*
		* Retrieves the speech segment for the given identifier.
		* @param[in] identifier				Speech segment identifier.
		* @returns							Pointer to the speech segment. Nullptr if not existing.
		*/
		const SpeechSegment* FindSpeechSegment(ObjectIdentifier identifier) const;


	}; // End of class Project.

}; // End of namespace app.


