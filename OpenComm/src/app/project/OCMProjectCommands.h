#pragma once
#include "types.h"
#include "OCMProjectData.h"
#include <functional>

namespace app
{

	/*
	* Callback function for when the actor is being added to the project. This callback
	* function is responsible for creating the media player for the actor as well as 
	* preparing any other gui-related states, and setting the media player id. Whenever
	* this callback returns false, it is assumed that something went wrong and the actor
	* add command is aborted.
	* @param[in]					Unique actor id.
	* @param[in]					Media file path.
	* @param[out]					Media player id.
	* @returns						True if MediaPlayer was successfully created and any
	*								actor-related state was properly initialized.
	*/
	typedef std::function<bool(uint32, string, uint32&)> ACTOR_ADD_CALLBACK;
	/*
	* Callback function for when the actor is being removed from the project. This callback
	* is responsible for removing any state related to the actor. Only when this function
	* returns true, is the actor removed from the project.
	* @param[in]					Unique actor id.
	* @param[in]					Media player id.
	* @returns						True if any actor-related state was properly removed from
	*								the application state.
	*/
	typedef std::function<bool(uint32, uint32)> ACTOR_REMOVE_CALLBACK;

	/*
	* Base for a project command.
	*/
	struct Command
	{
		/*
		* Apply the command.
		*/
		virtual bool Apply(OCMProjectData& projectData) = 0;
		/*
		* Revert the command.
		*/
		virtual bool Revert(OCMProjectData& projectData) = 0;

	}; // End of struct Command.

	
	/*
	* Represents the start of a command chain.Add this command to
	* the command stack to start a command chain. Then push one or
	* multiple commands to the command stack and finish with a 
	* CommandChainEnd to determine the end of a command. 
	*/
	struct CommandChainStart : public Command
	{
		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;
	};

	/*
	* Represents the end of a command chain. Add this command to
	* the command stack, after adding a CommandChainStart + one or 
	* multiple other commands, to allow for revert/redo of multiple
	* commands at once.
	*/
	struct CommandChainEnd : public Command
	{
		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;
	};

	struct AddAnnotationCommand : public Command
	{
		uint32 actorID;
		Annotation annotation;

		AddAnnotationCommand(uint32 actorID, Annotation annotation);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct AddAnnotationCommand.


	struct DeleteAnnotationCommand : public Command
	{
		ObjectIdentifier identifier;
		Annotation annotation;

		DeleteAnnotationCommand(ObjectIdentifier identifier);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct DeleteAnnotationCommand.

	struct SetAnnotationLabelCommand : public Command
	{
		ObjectIdentifier identifier;
		string label;
		string oldLabel;

		SetAnnotationLabelCommand(ObjectIdentifier identifier, string label);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;
	};

	struct SetAnnotationDescriptionCommand : public Command
	{
		ObjectIdentifier identifier;
		string description;
		string oldDescription;

		SetAnnotationDescriptionCommand(ObjectIdentifier identifier, string description);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;
	};


	struct SetAnnotationStartEndCommand : public Command
	{
		ObjectIdentifier identifier;
		int64 start, end;
		int64 oldStart, oldEnd;

		SetAnnotationStartEndCommand(ObjectIdentifier identifier, int64 start, int64 end);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;
	};


	struct SetActorLabelCommand : public Command
	{
		uint32 actorID;
		string label;
		string oldLabel;

		SetActorLabelCommand(uint32 actorID, string label);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct SetActorLabelCommand.


	struct SetActorMediaPathCommand : public Command
	{
		uint32 actorID;
		string mediaPath;
		string oldMediaPath;

		SetActorMediaPathCommand(uint32 actorID, string mediaPath);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct SetActorMediaPathCommand.

	struct SetActorMediaPlayerIDCommand : public Command
	{
		uint32 actorID;
		uint32 mediaPlayerID;
		uint32 oldMediaPlayerID;

		SetActorMediaPlayerIDCommand(uint32 actorID, uint32 mediaPlayerID);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct SetActorMediaPlayerIDCommand.

	struct SetProjectNameCommand : public Command
	{
		string projectName;
		string oldProjectName;

		SetProjectNameCommand(string projectName);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct SetProjectNameCommand.


	struct AddLabelCommand : public Command
	{
		string label;

		AddLabelCommand(string label);

		/*
		* After applying the command, it may be that the originally passed
		* label was changed to have a postfix if the label already existed.
		* It is recommended to check for this scenario after calling Apply.
		*/
		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct AddLabelCommand.


	struct RemoveLabelCommand : public Command
	{
		string label;

		/*
		* Index of the label at time of deletion.
		*/
		int32 index;

		RemoveLabelCommand(string label);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	private:
		/*
		* After calling Apply(), the given label is removed from any
		* annotation in the project. The annotations that were affected
		* by this command are stored in this list. In the revert actions,
		* each of the labels are restored to the annotations in the list.
		*/
		std::vector<ObjectIdentifier> removedLabels;

	}; // End of struct RemoveLabelCommand.


	struct RenameLabelCommand : public Command
	{
		string oldLabel;
		string newLabel;

		RenameLabelCommand(string oldLabel, string newlabel);

		/*
		* After applying the command, it may be that the originally passed
		* label was changed to have a prefix if the label already existed.
		* It is recommended to check for this scenario after calling Apply.
		*/
		virtual bool Apply(OCMProjectData& projectData) override;
		/*
		* It should technically not be possible that the "oldLabel"
		* receives a prefix when performing the revert action as
		* long as all project manipulations are undone in the same
		* order as they were performed. As long as the user manipulates
		* the project data only through the Project object, this should
		* not be possible.
		*/
		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct RenameLabelCommand.


	struct SetLabelColorCommand : public Command
	{
		uint32 oldColor;
		uint32 newColor;
		string label;

		SetLabelColorCommand(string label, uint32 newColor);

		/*
		* After applying the command, it may be that the originally passed
		* label was changed to have a prefix if the label already existed.
		* It is recommended to check for this scenario after calling Apply.
		*/
		virtual bool Apply(OCMProjectData& projectData) override;
		/*
		* It should technically not be possible that the "oldLabel"
		* receives a prefix when performing the revert action as
		* long as all project manipulations are undone in the same
		* order as they were performed. As long as the user manipulates
		* the project data only through the Project object, this should
		* not be possible.
		*/
		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct SetLabelColorCommand.

	struct AddLabelColorCommand : public Command
	{
		string label;
		uint32 color;

		AddLabelColorCommand(string label, uint32 color);

		/*
		* After applying the command, it may be that the originally passed
		* label was changed to have a prefix if the label already existed.
		* It is recommended to check for this scenario after calling Apply.
		*/
		virtual bool Apply(OCMProjectData& projectData) override;
		/*
		* It should technically not be possible that the "oldLabel"
		* receives a prefix when performing the revert action as
		* long as all project manipulations are undone in the same
		* order as they were performed. As long as the user manipulates
		* the project data only through the Project object, this should
		* not be possible.
		*/
		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct AddLabelColorCommand.

	struct RemoveLabelColorCommand : public Command
	{
		string label;
		uint32 color;

		RemoveLabelColorCommand(string label);

		/*
		* After applying the command, it may be that the originally passed
		* label was changed to have a prefix if the label already existed.
		* It is recommended to check for this scenario after calling Apply.
		*/
		virtual bool Apply(OCMProjectData& projectData) override;
		/*
		* It should technically not be possible that the "oldLabel"
		* receives a prefix when performing the revert action as
		* long as all project manipulations are undone in the same
		* order as they were performed. As long as the user manipulates
		* the project data only through the Project object, this should
		* not be possible.
		*/
		virtual bool Revert(OCMProjectData& projectData) override;
	};


	struct SelectItemCommand : public Command
	{
		ObjectIdentifier identifier;

		SelectItemCommand(ObjectIdentifier identifier);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct SelectItemCommand.


	struct DeselectItemCommand : public Command
	{
		ObjectIdentifier identifier;

		DeselectItemCommand(ObjectIdentifier identifier);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct DeselectItemCommand.


	struct MoveLabelPositionCommand : public Command
	{

		int32 labelIndex, newLabelIndex;

		/*
		* Labels to swap positions.
		*/
		MoveLabelPositionCommand(int32 labelIndex, int32 newLabelIndex);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;
	};


	struct ChangeProjectNameCommand : public Command
	{

		string newProjectName;
		string oldProjectName;

		ChangeProjectNameCommand(string newProjectName);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;
	};

	struct ChangeActorNameCommand : public Command
	{
		uint32 actorID;
		string newActorName;
		string oldActorName;

		ChangeActorNameCommand(uint32 actorID, string newActorName);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;
	};


	struct AddActorCommand : public Command
	{
		/*
		* Id that was assigned to the actor.
		*/
		uint32 actorID;
		/*
		* Actor information struct for creating an empty actor.
		*/
		ActorCreateData createData;
		
		/*
		* Callback function for when the actor is added to the project.
		* This function is called in the Apply() of the command. Whenever
		* the result of this callback is *false*, the command assumes that
		* an error occured somewhere outside of the project (for example
		* in setting up the GUI state), and aborts the action. When the
		* callback returns true, it is assumed that everything not related
		* to the project state was handled correctly.
		*/
		ACTOR_ADD_CALLBACK onActorAdd;
		/*
		* Callback function for when an actor is removed from the project.
		* This function is called in the Revert() of the command. Whenever
		* the result of this callback is *false*, the command assumes that
		* some error occured somewhere outside of the project (for example
		* in setting up the GUI state), and aborts the action. When the
		* callback returns true, it is assumed that everything not related
		* to the project state was handled correctly.
		*/
		ACTOR_REMOVE_CALLBACK onActorRemove;


		AddActorCommand(uint32 actorID, ActorCreateData createData, ACTOR_ADD_CALLBACK onActorAdd, ACTOR_REMOVE_CALLBACK onActorRemove);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct AddActorCommand.


	struct RemoveActorCommand : public Command
	{
		/*
		* Id that was assigned to the actor.
		*/
		uint32 actorID;
		/*
		* Stores the data for the deleted actor.
		*/
		OCMActorData actor;

		/*
		* Callback function for when the actor is added to the project.
		* This function is called in the Apply() of the command. Whenever
		* the result of this callback is *false*, the command assumes that
		* an error occured somewhere outside of the project (for example
		* in setting up the GUI state), and aborts the action. When the
		* callback returns true, it is assumed that everything not related
		* to the project state was handled correctly.
		*/
		ACTOR_ADD_CALLBACK onActorAdd;
		/*
		* Callback function for when an actor is removed from the project.
		* This function is called in the Revert() of the command. Whenever
		* the result of this callback is *false*, the command assumes that
		* some error occured somewhere outside of the project (for example
		* in setting up the GUI state), and aborts the action. When the
		* callback returns true, it is assumed that everything not related
		* to the project state was handled correctly.
		*/
		ACTOR_REMOVE_CALLBACK onActorRemove;


		RemoveActorCommand(uint32 actorID, ACTOR_ADD_CALLBACK onActorAdd, ACTOR_REMOVE_CALLBACK onActorRemove);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct AddActorCommand.


	struct VolumeChangeCommand : public Command
	{
		uint32 actorID;
		float32 oldVolume;
		float32 newVolume;

		VolumeChangeCommand(uint32 actorID, float32 newVolume);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct VolumeChangeCommand.

	struct ToggleMuteCommand : public Command
	{
		uint32 actorID;

		ToggleMuteCommand(uint32 actorID);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct ToggleMuteCommand.

	struct AdjustPlaybackOffsetCommand : public Command
	{
		uint32 actorID;
		int64 prevPlaybackOffset;
		int64 playbackOffset;

		AdjustPlaybackOffsetCommand(uint32 actorID, int64 playbackOffset);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct AdjustPlaybackOffsetCommand.

}; // End of namespace app.