#include "OCMProject.h"
#include "app/utilities/StringUtils.h"
#include "core/error/Assert.h"
#include "core/error/FatalError.h"
#include <glm/common.hpp>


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

	bool OCMProject::ItemExists(ObjectIdentifier identifier, std::vector<ObjectIdentifier>* ids)
	{
		auto it = std::find_if
		(
			ids->begin(),
			ids->end(),
			[&](const ObjectIdentifier& a)
			{
				return a.id == identifier.id && a.actorID == identifier.actorID;
			}
		);

		return it != ids->end();
	}


	std::unique_ptr<OCMProject> OCMProject::Create(ProjectCreateData createData)
	{
		// Construct the project data.
		OCMProjectData data{};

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


	bool OCMProject::SetKeyframeLabel(ObjectIdentifier identifier, string label)
	{
		return ApplyCommand(std::make_unique<SetKeyframeLabelCommand>(identifier, label));
	}

	bool OCMProject::SetTimespanLabel(ObjectIdentifier identifier, string label)
	{
		return ApplyCommand(std::make_unique<SetTimespanLabelCommand>(identifier, label));
	}


	bool OCMProject::SetKeyframeDescription(ObjectIdentifier identifier, string description)
	{
		return ApplyCommand(std::make_unique<SetKeyframeDescriptionCommand>(identifier, description));
	}

	bool OCMProject::SetTimespanDescription(ObjectIdentifier identifier, string description)
	{
		return ApplyCommand(std::make_unique<SetTimespanDescriptionCommand>(identifier, description));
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
		return ApplyCommand(std::make_unique<RemoveLabelCommand>(label));
	}

	bool OCMProject::RenameLabel(string oldLabel, string& newLabel)
	{
		if (!ApplyCommand(std::make_unique<RenameLabelCommand>(oldLabel, newLabel)))
		{
			return false;
		}
		// Retrieve the final label name.
		newLabel = dynamic_cast<RenameLabelCommand*>(m_CommandStack.back().get())->newLabel;
		return true;
	}


	bool OCMProject::ToggleSelectKeyframeAnnotation(ObjectIdentifier identifier)
	{
		std::vector<ObjectIdentifier>* ids = &m_ProjectData.selectedKeyframeAnnotations;

		// Item was selected.
		if (ItemExists(identifier, ids))
		{
			if (ApplyCommand(std::make_unique<DeselectItemCommand>(identifier, ids)))
			{
				return false;
			}
			return true;
		}
		// Item was not selected.
		else
		{
			if (ApplyCommand(std::make_unique<SelectItemCommand>(identifier, ids)))
			{
				return true;
			}
			return false;
		}
	}

	bool OCMProject::ToggleSelectTimespanAnnotation(ObjectIdentifier identifier)
	{
		std::vector<ObjectIdentifier>* ids = &m_ProjectData.selectedTimespanAnnotations;

		// Item was selected.
		if (ItemExists(identifier, ids))
		{
			if (ApplyCommand(std::make_unique<DeselectItemCommand>(identifier, ids)))
			{
				return false;
			}
			return true;
		}
		// Item was not selected.
		else
		{
			if (ApplyCommand(std::make_unique<SelectItemCommand>(identifier, ids)))
			{
				return true;
			}
			return false;
		}
	}

	bool OCMProject::ToggleSelectSpeechSegment(ObjectIdentifier identifier)
	{
		std::vector<ObjectIdentifier>* ids = &m_ProjectData.selectedSpeechSegments;

		// Item was selected.
		if (ItemExists(identifier, ids))
		{
			if (ApplyCommand(std::make_unique<DeselectItemCommand>(identifier, ids)))
			{
				return false;
			}
			return true;
		}
		// Item was not selected.
		else
		{
			if (ApplyCommand(std::make_unique<SelectItemCommand>(identifier, ids)))
			{
				return true;
			}
			return false;
		}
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

		// Try redoing the command at the command cursor. On faillure, 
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


	bool OCMProject::IsDirty()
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


	VectorRange<ObjectIdentifier> OCMProject::SelectedKeyframes()
	{
		return VectorRange<ObjectIdentifier>{ &m_ProjectData.selectedKeyframeAnnotations };
	}

	ConstVectorRange<ObjectIdentifier> OCMProject::SelectedKeyframes() const
	{
		return ConstVectorRange<ObjectIdentifier>{ &m_ProjectData.selectedKeyframeAnnotations };
	}


	VectorRange<ObjectIdentifier> OCMProject::SelectedTimespans()
	{
		return VectorRange<ObjectIdentifier>{ &m_ProjectData.selectedTimespanAnnotations };
	}

	ConstVectorRange<ObjectIdentifier> OCMProject::SelectedTimespans() const
	{
		return ConstVectorRange<ObjectIdentifier>{ &m_ProjectData.selectedTimespanAnnotations };
	}


	VectorRange<ObjectIdentifier> OCMProject::SelectedSpeechSegments()
	{
		return VectorRange<ObjectIdentifier>{ &m_ProjectData.selectedSpeechSegments };
	}

	ConstVectorRange<ObjectIdentifier> OCMProject::SelectedSpeechSegments() const
	{
		return ConstVectorRange<ObjectIdentifier>{ &m_ProjectData.selectedSpeechSegments };
	}


	std::vector<ObjectIdentifier>* OCMProject::GetSelectedKeyframeAnnotations()
	{
		return &m_ProjectData.selectedKeyframeAnnotations;
	}

	std::vector<ObjectIdentifier>* OCMProject::GetSelectedTimespanAnnotations()
	{
		return &m_ProjectData.selectedTimespanAnnotations;
	}

	std::vector<ObjectIdentifier>* OCMProject::GetSelectedSpeechSegments()
	{
		return &m_ProjectData.selectedSpeechSegments;
	}


	OCMActorData* OCMProject::GetActor(uint32 id)
	{
		if (m_ProjectData.actorData.find(id) == m_ProjectData.actorData.end())
		{
			return nullptr;
		}

		return &m_ProjectData.actorData[id];
	}

	string OCMProject::GetProjectName()
	{
		return m_ProjectData.projectName;
	}

	OCMProjectData* OCMProject::GetProjectData()
	{
		return &m_ProjectData;
	}

}; // End of namespace app.