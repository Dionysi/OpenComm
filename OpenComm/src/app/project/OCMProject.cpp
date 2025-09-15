#include "OCMProject.h"
#include "app/utilities/StringUtils.h"
#include "core/error/Assert.h"
#include "core/error/FatalError.h"
#include <glm/common.hpp>
#include "core/debug/Log.h"


namespace app
{

	OCMProject::OCMProject(OCMProjectData data)
		: m_ProjectData(data)
	{
		// Retrieve largest actor id.
		m_NextActorID = 1;

		for (auto& kv : m_ProjectData.actorData)
		{
			if (kv.second.actorID >= m_NextActorID)
			{
				m_NextActorID = kv.second.actorID + 1;
			}
		}
	}


	bool OCMProject::ApplyCommand(std::unique_ptr<Command> command)
	{
		// Try apply command.
		if (!command->Apply(m_ProjectData))
		{
			// Command failed, do not update the stack.
			return false;
		}

		// Debug saveguard to enforce that the cursor does not point
		// outside of the command stack.
		ASSERT_DEBUG(m_CommandCursor <= m_CommandStack.size());

		// Command cursor does not point to the back of the stack.
		// Purge the tail of the stack.
		if (m_CommandCursor < m_CommandStack.size())
		{
			m_CommandStack.erase(m_CommandStack.begin() + m_CommandCursor, m_CommandStack.end());
		}

		// Add the command cursor the back of the stack. 
		m_CommandStack.push_back(std::move(command));
		m_CommandCursor++;

		return true;
	}


	bool OCMProject::RevertSingleCommand()
	{
		// Revert the command. On faillure we do not decrement the command cursor.
		if (!m_CommandStack[m_CommandCursor - 1]->Revert(m_ProjectData))
		{
			return false;
		}

		m_CommandCursor--;

		// We reset beyond the previous save state. Indicate that we require a full save.
		if (m_CommandCursor < m_SavedCommandCursor)
		{
			m_SavedCommandCursor = UINT64_MAX;
		}

		return true;
	}

	bool OCMProject::RedoSingleCommand()
	{
		// Try redoing the command at the command cursor. On failure, 
		// command cursor does not get updated.
		if (!m_CommandStack[m_CommandCursor]->Apply(m_ProjectData))
		{
			// Command failed.
			return false;
		}

		// Update the command cursor.
		m_CommandCursor++;

		return true;
	}


	bool OCMProject::RevertCommandChain()
	{
		while (m_CommandCursor > 0)
		{
			// Check if at the start of the command chain.
			CommandChainStart* ccs = dynamic_cast<CommandChainStart*>(m_CommandStack[m_CommandCursor - 1].get());

			if (ccs)
			{
				// Start of chain found. Revert CommandChainStart and return.
				RevertSingleCommand();
				return true;
			}

			// Check if we found a commmand chain within the command chain. 
			CommandChainEnd* cce = dynamic_cast<CommandChainEnd*>(m_CommandStack[m_CommandCursor - 1].get());

			// Command chain found within command chain. Revert chain.
			if (cce)
			{
				// Revert the CommandChainEnd.
				RevertSingleCommand();
				// Revert remainder of chain.
				if (!RevertCommandChain())
				{
					core::Debug::Log("Failed to revert command chain within command chain.");
					return false;
				}
			}
			// Revert the next command.
			else
			{
				if (!RevertSingleCommand())
				{
					core::Debug::Log("Failed to revert command in command chain.");
					return false;
				}
			}

		}

		// Exhausted command stack.
		return false;
	}

	bool OCMProject::RedoCommandChain()
	{
		while (m_CommandCursor < m_CommandStack.size())
		{
			// Check if at the end of the command chain.
			CommandChainEnd* cce = dynamic_cast<CommandChainEnd*>(m_CommandStack[m_CommandCursor].get());

			if (cce)
			{
				// End of chain found. Revert CommandChainEnd and return.
				RedoSingleCommand();
				return true;
			}

			// Check if we found a commmand chain within the command chain. 			
			CommandChainStart* ccs = dynamic_cast<CommandChainStart*>(m_CommandStack[m_CommandCursor].get());

			if (ccs)
			{
				// Redo the CommandChainStart command.
				RedoSingleCommand();
				// Redo the remainder of the stack.
				if (!RedoCommandChain())
				{
					core::Debug::Log("Failed to redo command chain within command chain.");
					return false;
				}
			}
			// Redo the next command.
			else
			{
				if (!RedoSingleCommand())
				{
					core::Debug::Log("Failed to redo command in command chain.");
					return false;
				}
			}
		}

		// Exhausted command stack.
		return false;
	}


	bool OCMProject::IsItemSelected(ObjectIdentifier identifier)
	{
		auto it = std::find_if
		(
			m_ProjectData.selectedItems.begin(),
			m_ProjectData.selectedItems.end(),
			[&](const ObjectIdentifier& a)
			{
				return a.id == identifier.id && a.actorID == identifier.actorID;
			}
		);

		return it != m_ProjectData.selectedItems.end();
	}


	std::unique_ptr<OCMProject> OCMProject::Create(ProjectCreateData createData)
	{
		// Construct the project data.
		OCMProjectData data{};

		// Always add the "empty" label the project.
		data.labels.push_back("None");

		// Set project name.
		data.projectName = createData.projectName;

		// Next actor id always starts from 1. 
		// 0 is reserved to store the project itself
		// as an actor.
		uint32 nextActorID = 1;

		// Go over each of the actors and add them to the project. 
		for (const ActorCreateData& actorCreateData : createData.actors)
		{

			OCMActorData actorData{};

			actorData.label = actorCreateData.label;
			actorData.actorID = nextActorID++;
			actorData.mediaPath = actorCreateData.mediaPath;
			actorData.mediaPlayerID = actorCreateData.mediaPlayerID;

			// Add actor to project.
			data.actorData[actorData.actorID] = actorData;
		}

		return std::unique_ptr<OCMProject>(new OCMProject(data));
	}

	std::unique_ptr<OCMProject> OCMProject::Load(string path)
	{
		// TODO: load data from project file from disk.
		return nullptr;
	}

	OCMProject::~OCMProject()
	{
		// TODO: if the user has any unsaved data, back-up 
		// automatically in separate save-file.
	}


	/* Project manipulation functions. */

	bool OCMProject::AddKeyframeAnnotation(uint32 actorID, KeyframeAnnotation annotation, uint32& id)
	{
		// Set correct id for annotation.
		annotation.id = m_NextItemID;

		// Check if the item contains a label that does not exist in the project.
		if (std::find(m_ProjectData.labels.begin(), m_ProjectData.labels.end(), annotation.data.label)
			== m_ProjectData.labels.end())
		{
			// TODO: add label to project. 
			// For testing purposes only, clear label.
			annotation.data.label = m_ProjectData.labels[0];
		}

		// Create command and apply.
		if (!ApplyCommand(std::make_unique<AddKeyframeCommand>(actorID, annotation)))
		{
			return false;
		}

		// On success retrieve the id and increment the counter.
		id = m_NextItemID++;

		return true;
	}

	bool OCMProject::AddTimespanAnnotation(uint32 actorID, TimespanAnnotation annotation, uint32& id)
	{
		// Set correct id for annotation.
		annotation.id = m_NextItemID;

		// Make sure that start and end are set properly.
		if (annotation.start > annotation.end) std::swap(annotation.start, annotation.end);

		// Check if the item contains a label that does not exist in the project.
		if (std::find(m_ProjectData.labels.begin(), m_ProjectData.labels.end(), annotation.data.label)
			== m_ProjectData.labels.end())
		{
			// TODO: add label to project. 
			// For testing purposes only, clear label.
			annotation.data.label = m_ProjectData.labels[0];
		}

		// Create command and apply.
		if (!ApplyCommand(std::make_unique<AddTimespanCommand>(actorID, annotation)))
		{
			return false;
		}

		// On success retrieve the id and increment the counter.
		id = m_NextItemID++;

		return true;
	}

	bool OCMProject::AddSpeechSegment(uint32 actorID, SpeechSegment segment, uint32& id)
	{
		// Set correct id for segment.
		segment.id = m_NextItemID;

		// Make sure that start and end are set properly.
		if (segment.start > segment.end) std::swap(segment.start, segment.end);

		// Create command and apply.
		if (!ApplyCommand(std::make_unique<AddSpeechSegmentCommand>(actorID, segment)))
		{
			return false;
		}

		// On success retrieve the id and increment the counter.
		id = m_NextItemID++;

		return true;
	}


	bool OCMProject::DeleteKeyframeAnnotation(ObjectIdentifier identifier, KeyframeAnnotation& annotation)
	{
		if (!ApplyCommand(std::make_unique<DeleteKeyFrameCommand>(identifier)))
		{
			return false;
		}

		// On success retrieve the annotation.
		annotation = dynamic_cast<DeleteKeyFrameCommand*>(m_CommandStack.back().get())->annotation;
		return true;
	}

	bool OCMProject::DeleteTimespanAnnotation(ObjectIdentifier identifier, TimespanAnnotation& annotation)
	{
		if (!ApplyCommand(std::make_unique<DeleteTimespanCommand>(identifier)))
		{
			return false;
		}

		// On success retrieve the annotation.
		annotation = dynamic_cast<DeleteTimespanCommand*>(m_CommandStack.back().get())->annotation;
		return true;
	}

	bool OCMProject::DeleteSpeechSegment(ObjectIdentifier identifier, SpeechSegment& segment)
	{
		if (!ApplyCommand(std::make_unique<DeleteSpeechSegmentCommand>(identifier)))
		{
			return false;
		}

		// On success retrieve the segment.
		segment = dynamic_cast<DeleteSpeechSegmentCommand*>(m_CommandStack.back().get())->segment;
		return true;
	}

	bool OCMProject::DeleteItem(ObjectIdentifier identifier)
	{
		// Check if item is selected.
		bool itemSelected = IsItemSelected(identifier);

		if (itemSelected)
		{
			// Start command chain to chain select/deselect + delete together.
			StartCommandChain();
			// Deselect the item.
			ToggleSelectItem(identifier);
		}

		// Search for the item in the project.
		std::unique_ptr<Command> cmd;
		if (FindKeyframeAnnotation(identifier))
		{
			cmd = std::make_unique<DeleteKeyFrameCommand>(identifier);
		}
		else if (FindTimespanAnnotation(identifier))
		{
			cmd = std::make_unique<DeleteTimespanCommand>(identifier);
		}
		else if (FindSpeechSegment(identifier))
		{
			cmd = std::make_unique<DeleteSpeechSegmentCommand>(identifier);
		}

		// Check if the item was found in the project.
		if (!cmd) return false;

		// Try to apply the delete command.
		if (!ApplyCommand(std::move(cmd)))
		{
			return false;
		}

		// End the command chain.
		if (itemSelected)
		{
			EndCommandChain();
		}

		// Success.
		return true;
	}


	bool OCMProject::SetKeyframeLabel(ObjectIdentifier identifier, string label)
	{
		return ApplyCommand(std::make_unique<SetKeyframeLabelCommand>(identifier, label));
	}

	bool OCMProject::SetTimespanLabel(ObjectIdentifier identifier, string label)
	{
		return ApplyCommand(std::make_unique<SetTimespanLabelCommand>(identifier, label));
	}

	bool OCMProject::SetItemLabel(ObjectIdentifier identifier, string label)
	{
		// Search for the item in the project.
		std::unique_ptr<Command> cmd;
		if (FindKeyframeAnnotation(identifier))
		{
			cmd = std::make_unique<SetKeyframeLabelCommand>(identifier, label);
		}
		else if (FindTimespanAnnotation(identifier))
		{
			cmd = std::make_unique<SetTimespanLabelCommand>(identifier, label);
		}

		// Check if item was found.
		if (!cmd) return false;

		// Try to apply the label command.
		if (!ApplyCommand(std::move(cmd)))
		{
			return false;
		}

		// Success.
		return true;
	}


	bool OCMProject::SetKeyframeDescription(ObjectIdentifier identifier, string description)
	{
		return ApplyCommand(std::make_unique<SetKeyframeDescriptionCommand>(identifier, description));
	}

	bool OCMProject::SetTimespanDescription(ObjectIdentifier identifier, string description)
	{
		return ApplyCommand(std::make_unique<SetTimespanDescriptionCommand>(identifier, description));
	}

	bool OCMProject::SetItemDescription(ObjectIdentifier identifier, string description)
	{
		// Search for the item in the project.
		std::unique_ptr<Command> cmd;
		if (FindKeyframeAnnotation(identifier))
		{
			cmd = std::make_unique<SetKeyframeDescriptionCommand>(identifier, description);
		}
		else if (FindTimespanAnnotation(identifier))
		{
			cmd = std::make_unique<SetTimespanDescriptionCommand>(identifier, description);
		}
		else if (FindSpeechSegment(identifier))
		{
			cmd = std::make_unique<SetSpeechSegmentTextCommand>(identifier, description);
		}

		// Check if item was found.
		if (!cmd) return false;

		// Try to apply the label command.
		if (!ApplyCommand(std::move(cmd)))
		{
			return false;
		}

		// Success.
		return true;
	}


	bool OCMProject::SetSpeechSegmentText(ObjectIdentifier identifier, string text)
	{
		return ApplyCommand(std::make_unique<SetSpeechSegmentTextCommand>(identifier, text));
	}


	bool OCMProject::AdjustKeyframeTimestamp(ObjectIdentifier identifier, int64 timestamp)
	{
		return ApplyCommand(std::make_unique<AdjustKeyframeTimestampCommand>(identifier, timestamp));
	}

	bool OCMProject::AdjustTimespanStartEnd(ObjectIdentifier identifier, int64 start, int64 end)
	{
		// Ensure right start and end.
		if (start > end) std::swap(start, end);


		return ApplyCommand(std::make_unique<AdjustTimespanStartEndCommand>(identifier, start, end));
	}

	bool OCMProject::AdjustSpeechSegmentStartEnd(ObjectIdentifier identifier, int64 start, int64 end)
	{
		// Ensure right start and end.
		if (start > end) std::swap(start, end);

		return ApplyCommand(std::make_unique<AdjustSpeechSegmentStartEndCommand>(identifier, start, end));
	}


	bool OCMProject::SetActorLabel(uint32 actorID, string label)
	{
		return ApplyCommand(std::make_unique<SetActorLabelCommand>(actorID, label));
	}

	bool OCMProject::SetActorMediaPath(uint32 actorID, string path)
	{
		return ApplyCommand(std::make_unique<SetActorMediaPathCommand>(actorID, path));
	}

	bool OCMProject::SetActorMediaPlayerID(uint32 actorID, uint32 mediaPlayerID)
	{
		return ApplyCommand(std::make_unique<SetActorMediaPlayerIDCommand>(actorID, mediaPlayerID));
	}


	bool OCMProject::SetProjectName(string projectName)
	{
		return ApplyCommand(std::make_unique<SetProjectNameCommand>(projectName));
	}

	bool OCMProject::AddLabel(string& label)
	{
		if (label.empty()) return false;

		if (!ApplyCommand(std::make_unique<AddLabelCommand>(label)))
		{
			return false;
		}

		// Retrieve the final label name.
		label = dynamic_cast<AddLabelCommand*>(m_CommandStack.back().get())->label;
		return true;
	}

	bool OCMProject::RemoveLabel(string label)
	{
		if (m_ProjectData.labels.size() > 0)
		{
			// Default label.
			if (m_ProjectData.labels[0] == label)
			{
				return false;
			}
		}

		if (label.empty()) return false;

		return ApplyCommand(std::make_unique<RemoveLabelCommand>(label));
	}

	bool OCMProject::RenameLabel(string oldLabel, string& newLabel)
	{
		if (oldLabel.empty() || newLabel.empty()) return false;

		if (m_ProjectData.labels.size() > 0)
		{
			if (m_ProjectData.labels[0] == oldLabel)
			{
				return false;
			}
		}

		if (!ApplyCommand(std::make_unique<RenameLabelCommand>(oldLabel, newLabel)))
		{
			return false;
		}
		// Retrieve the final label name.
		newLabel = dynamic_cast<RenameLabelCommand*>(m_CommandStack.back().get())->newLabel;
		return true;
	}

	bool OCMProject::SwapLabels(string a, string b)
	{
		// Can't swap label with itself.
		if (a == b) return false;

		if (!ApplyCommand(std::make_unique<SwapLabelPositionsCommand>(a, b)))
		{
			return false;
		}

		return true;
	}


	bool OCMProject::SwapLabels(int32 a, int32 b)
	{
		if (a < 0 || a >= m_ProjectData.labels.size()) return false;
		if (b < 0 || b >= m_ProjectData.labels.size()) return false;

		return SwapLabels(m_ProjectData.labels[a], m_ProjectData.labels[b]);
	}

	bool OCMProject::ToggleSelectItem(ObjectIdentifier identifier)
	{
		// Item currently selected: deselect item.
		if (IsItemSelected(identifier))
		{
			if (ApplyCommand(std::make_unique<DeselectItemCommand>(identifier)))
			{
				return false;
			}
			return true;
		}
		// Item not selected: select item.
		else
		{
			if (ApplyCommand(std::make_unique<SelectItemCommand>(identifier)))
			{
				return true;
			}
			return false;
		}
	}

	bool OCMProject::MoveLabel(int32 a, int32 b)
	{
		// Check if out of bounds.
		if (a <= 0 || a > m_ProjectData.labels.size()) return false;
		if (b <= 0 || b > m_ProjectData.labels.size()) return false;
		if (a == b) return false;

		if (!ApplyCommand(std::make_unique<MoveLabelPositionCommand>(a, b)))
		{
			return false;
		}

		return true;
	}


	bool OCMProject::StartCommandChain()
	{
		if (!ApplyCommand(std::make_unique<CommandChainStart>()))
		{
			return false;
		}

		return true;
	}

	bool OCMProject::EndCommandChain()
	{
		if (!ApplyCommand(std::make_unique<CommandChainEnd>()))
		{
			return false;
		}

		return true;
	}


	bool OCMProject::RevertCommand()
	{
		// No more commands to revert.
		if (m_CommandCursor == 0)
		{
			return false;
		}

		// Debug saveguard to enforce that the cursor does not point
		// outside of the command stack.
		ASSERT_DEBUG(m_CommandCursor <= m_CommandStack.size());

		// Check to see if we require to revert the end of a command stack.
		CommandChainEnd* cce = dynamic_cast<CommandChainEnd*>(m_CommandStack[m_CommandCursor - 1].get());

		// Revert command chain.
		if (cce)
		{
			// Revert the CommandChainEnd command.
			RevertSingleCommand();

			// Revert the remainder of the command chain.
			return RevertCommandChain();
		}
		// Revert single command.
		else return RevertSingleCommand();
	}

	bool OCMProject::RedoCommand()
	{
		// Action cursor points to the top of the command stack.
		if (m_CommandCursor == m_CommandStack.size())
		{
			return false;
		}

		// Debug saveguard to enforce that the cursor does not point
		// outside of the command stack.
		ASSERT_DEBUG(m_CommandCursor <= m_CommandStack.size());

		// Check to see if we require to revert the end of a command stack.
		CommandChainStart* ccs = dynamic_cast<CommandChainStart*>(m_CommandStack[m_CommandCursor].get());

		// Redo the actions in the command chain.
		if (ccs)
		{
			// Redo the CommandChainStart command.
			RedoSingleCommand();

			// Redo the remainder of the comand chain.
			return RedoCommandChain();
		}
		// Redo single command.
		else return RedoSingleCommand();
	}


	void OCMProject::StartMock()
	{
		// Already tracking mock changes, only one "save" at a time.
		if (m_TrackMockChanges) return;

		m_TrackMockChanges = true;
		m_MockCommandCursor = m_CommandCursor;
	}

	void OCMProject::ClearMock()
	{

		while (m_CommandCursor > m_MockCommandCursor)
		{
			if (!RevertCommand())
			{
				ERROR("Failed to revert mock command.");
			}
		}

		m_TrackMockChanges = false;
	}

	void OCMProject::CommitMock()
	{
	}


	bool OCMProject::IsDirty() const
	{
		// Select the proper command cursor.
		uint64 cmdCursor = m_TrackMockChanges ? m_MockCommandCursor : m_CommandCursor;

		// Dirty if the command cursor and the saved command cursor are not equal.
		return m_SavedCommandCursor != cmdCursor;
	}

	bool OCMProject::Save()
	{
		// TODO
		return false;
	}

	bool OCMProject::SaveAs()
	{
		// TODO
		return false;
	}


	/* Iterators and data access. */

	MapRange<uint32, OCMActorData> OCMProject::Actors()
	{
		return MapRange<uint32, OCMActorData>{ &m_ProjectData.actorData };
	}

	ConstMapRange<uint32, OCMActorData> OCMProject::Actors() const
	{
		return ConstMapRange<uint32, OCMActorData>{ &m_ProjectData.actorData };
	}


	VectorRange<string> OCMProject::Labels()
	{
		return VectorRange<string>{ &m_ProjectData.labels };
	}

	ConstVectorRange<string> OCMProject::Labels() const
	{
		return ConstVectorRange<string>{ &m_ProjectData.labels };
	}


	VectorRange<KeyframeAnnotation> OCMProject::KeyframeAnnotations()
	{
		return VectorRange<KeyframeAnnotation>{ &m_ProjectData.keyframeAnnotations };
	}

	ConstVectorRange<KeyframeAnnotation> OCMProject::KeyframeAnnotations() const
	{
		return ConstVectorRange<KeyframeAnnotation>{ &m_ProjectData.keyframeAnnotations };
	}


	VectorRange<TimespanAnnotation> OCMProject::TimespanAnnotations()
	{
		return VectorRange<TimespanAnnotation>{ &m_ProjectData.timespanAnnotations };
	}

	ConstVectorRange<TimespanAnnotation> OCMProject::TimespanAnnotations() const
	{
		return ConstVectorRange<TimespanAnnotation>{ &m_ProjectData.timespanAnnotations };
	}


	VectorRange<SpeechSegment> OCMProject::SpeechSegments()
	{
		return VectorRange<SpeechSegment>{ &m_ProjectData.speechSegments };
	}

	ConstVectorRange<SpeechSegment> OCMProject::SpeechSegments() const
	{
		return ConstVectorRange<SpeechSegment>{ &m_ProjectData.speechSegments };
	}


	VectorRange<ObjectIdentifier> OCMProject::SelectedItems()
	{
		return VectorRange<ObjectIdentifier>{ &m_ProjectData.selectedItems };
	}

	ConstVectorRange<ObjectIdentifier> OCMProject::SelectedItems() const
	{
		return ConstVectorRange<ObjectIdentifier>{ &m_ProjectData.selectedItems };
	}




	const std::vector<ObjectIdentifier>& OCMProject::GetSelectedItems() const
	{
		return m_ProjectData.selectedItems;
	}


	const string& OCMProject::ProjectName() const
	{
		return m_ProjectData.projectName;
	}

	const OCMActorData* OCMProject::GetActor(uint32 id) const
	{
		auto it = m_ProjectData.actorData.find(id);
		if (it == m_ProjectData.actorData.end())
		{
			return nullptr;
		}

		return &it->second;
	}

	const std::vector<string>& OCMProject::GetLabels() const
	{
		return m_ProjectData.labels;
	}


	const KeyframeAnnotation* OCMProject::FindKeyframeAnnotation(ObjectIdentifier identifier) const
	{
		// Retrieve the actor.
		const OCMActorData* actor = GetActor(identifier.actorID);
		if (!actor) return nullptr;

		// Find keyframe annotation for actor.
		auto it = std::find_if(
			actor->keyframeAnnotations.begin(),
			actor->keyframeAnnotations.end(),
			[&](const KeyframeAnnotation& a)
			{
				return a.id == identifier.id;
			}
		);

		if (it == actor->keyframeAnnotations.end()) return nullptr;

		return &it[0];
	}

	const TimespanAnnotation* OCMProject::FindTimespanAnnotation(ObjectIdentifier identifier) const
	{
		// Retrieve the actor.
		const OCMActorData* actor = GetActor(identifier.actorID);
		if (!actor) return nullptr;

		// Find timespan annotation for actor.
		auto it = std::find_if(
			actor->timespanAnnotations.begin(),
			actor->timespanAnnotations.end(),
			[&](const TimespanAnnotation& a)
			{
				return a.id == identifier.id;
			}
		);

		if (it == actor->timespanAnnotations.end()) return nullptr;

		return &it[0];
	}

	const SpeechSegment* OCMProject::FindSpeechSegment(ObjectIdentifier identifier) const
	{
		// Retrieve the actor.
		const OCMActorData* actor = GetActor(identifier.actorID);
		if (!actor) return nullptr;

		// Find speech segment for actor.
		auto it = std::find_if(
			actor->speechSegments.begin(),
			actor->speechSegments.end(),
			[&](const SpeechSegment& a)
			{
				return a.id == identifier.id;
			}
		);

		if (it == actor->speechSegments.end()) return nullptr;

		return &it[0];
	}


}; // End of namespace app.