#pragma once
#include "types.h"
#include "OCMProjectData.h"

namespace app
{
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


	struct AddKeyframeCommand : public Command
	{
		uint32 actorID;
		KeyframeAnnotation annotation;


		AddKeyframeCommand(uint32 actorID, KeyframeAnnotation annotation);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct AddKeyframeCommand.


	struct AddTimespanCommand : public Command
	{
		uint32 actorID;
		TimespanAnnotation annotation;


		AddTimespanCommand(uint32 actorID, TimespanAnnotation annotation);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct AddTimespanCommand.


	struct AddSpeechSegmentCommand : public Command
	{
		uint32 actorID;
		SpeechSegment segment;


		AddSpeechSegmentCommand(uint32 actorID, SpeechSegment segment);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct AddSpeechSegmentCommand.


	struct DeleteKeyFrameCommand : public Command
	{
		ObjectIdentifier identifier;
		KeyframeAnnotation annotation;

		DeleteKeyFrameCommand(ObjectIdentifier identifier);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct DeleteKeyFrameCommand.


	struct DeleteTimespanCommand : public Command
	{
		ObjectIdentifier identifier;
		TimespanAnnotation annotation;

		DeleteTimespanCommand(ObjectIdentifier identifier);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct DeleteTimespanCommand.


	struct DeleteSpeechSegmentCommand : public Command
	{
		ObjectIdentifier identifier;
		SpeechSegment segment;

		DeleteSpeechSegmentCommand(ObjectIdentifier identifier);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct DeleteSpeechSegmentCommand.


	struct SetKeyframeLabelCommand : public Command
	{

		ObjectIdentifier identifier;
		string label;
		string oldLabel;

		SetKeyframeLabelCommand(ObjectIdentifier identifier, string label);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct SetKeyframeLabelCommand.

	struct SetTimespanLabelCommand : public Command
	{

		ObjectIdentifier identifier;
		string label;
		string oldLabel;

		SetTimespanLabelCommand(ObjectIdentifier identifier, string label);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct SetKeyframeLabelCommand.


	struct SetKeyframeDescriptionCommand : public Command
	{

		ObjectIdentifier identifier;
		string description;
		string oldDescription;

		SetKeyframeDescriptionCommand(ObjectIdentifier identifier, string description);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct SetKeyframeDescriptionCommand.

	struct SetTimespanDescriptionCommand : public Command
	{

		ObjectIdentifier identifier;
		string description;
		string oldDescription;

		SetTimespanDescriptionCommand(ObjectIdentifier identifier, string description);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct SetKeyframeDescriptionCommand.

	struct SetSpeechSegmentTextCommand : public Command
	{

		ObjectIdentifier identifier;
		string text;
		string oldText;

		SetSpeechSegmentTextCommand(ObjectIdentifier identifier, string text);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct SetSpeechSegmentTextCommand.

	struct AdjustKeyframeTimestampCommand : public Command
	{
		ObjectIdentifier identifier;
		int64 timestamp;
		int64 oldTimestamp;

		AdjustKeyframeTimestampCommand(ObjectIdentifier identifier, int64 timestamp);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct AdjustKeyframeTimestampCommand.

	struct AdjustTimespanStartEndCommand : public Command
	{
		ObjectIdentifier identifier;
		int64 start, end;
		int64 oldStart, oldEnd;

		AdjustTimespanStartEndCommand(ObjectIdentifier identifier, int64 start, int64 end);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct AdjustTimestampStartEndCommand.

	struct AdjustSpeechSegmentStartEndCommand : public Command
	{
		ObjectIdentifier identifier;
		int64 start, end;
		int64 oldStart, oldEnd;

		AdjustSpeechSegmentStartEndCommand(ObjectIdentifier identifier, int64 start, int64 end);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct AdjustSpeechSegmentStartEndCommand.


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
		std::vector<ObjectIdentifier> removedKeyframeLabels;
		/*
		* After calling Apply(), the given label is removed from any
		* annotation in the project. The annotations that were affected
		* by this command are stored in this list. In the revert actions,
		* each of the labels are restored to the annotations in the list.
		*/
		std::vector<ObjectIdentifier> removedTimespanLabels;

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


	struct AddActorCommand : public Command
	{
		ActorCreateData actorCreateData;

		AddActorCommand(ActorCreateData actorCreateData);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct AddActorCommand.


	struct RemoveActorCommand : public Command
	{
		uint32 actorID;

		RemoveActorCommand(uint32 actorID);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct RemoveActorCommand.


	struct SelectItemCommand : public Command
	{
		ObjectIdentifier identifier;

		SelectItemCommand(ObjectIdentifier identifier);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct SelectKeyframeCommand.


	struct DeselectItemCommand : public Command
	{
		ObjectIdentifier identifier;

		DeselectItemCommand(ObjectIdentifier identifier);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;

	}; // End of struct DeselectItemCommand.


	struct SwapLabelPositionsCommand : public Command
	{
		/*
		* Labels to be swapped.
		*/
		string a, b;

		/*
		* Labels to swap positions.
		*/
		SwapLabelPositionsCommand(string a, string b);

		virtual bool Apply(OCMProjectData& projectData) override;

		virtual bool Revert(OCMProjectData& projectData) override;
	};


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

}; // End of namespace app.