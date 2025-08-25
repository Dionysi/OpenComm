#include "OCMProject.h"
#include "app/utilities/StringUtils.h"
#include "core/error/Assert.h"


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

		// Add an actor for the project itself if it does not yet exist.
		if (m_ProjectData.actorData.find(0) == m_ProjectData.actorData.end())
		{
			OCMActorData actorData{};

			actorData.label = m_ProjectData.projectName;
			actorData.actorID = 0;
			actorData.mediaPath = "";
			actorData.mediaPlayerID = UINT32_MAX;

			m_ProjectData.actorData[actorData.actorID] = actorData;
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

	void OCMProject::SetDirty()
	{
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

	bool OCMProject::AddKeyframeAnnotation(uint32 actorID, KeyframeAnnotation& annotation, uint32& id)
	{
		// Create command and apply.
		if (!ApplyCommand(std::make_unique<AddKeyframeCommand>(actorID, annotation)))
		{
			return false;
		}

		// On success retrieve te id.
		id = dynamic_cast<AddKeyframeCommand*>(m_CommandStack.back().get())->actorID;
		return true;
	}

	bool OCMProject::AddTimespanAnnotation(uint32 actorID, TimespanAnnotation& annotation, uint32& id)
	{
		// Create command and apply.
		if (!ApplyCommand(std::make_unique<AddTimespanCommand>(actorID, annotation)))
		{
			return false;
		}

		// On success retrieve te id.
		id = dynamic_cast<AddTimespanCommand*>(m_CommandStack.back().get())->actorID;
		return true;
	}

	bool OCMProject::AddSpeechSegment(uint32 actorID, SpeechSegment& segment, uint32& id)
	{
		// Create command and apply.
		if (!ApplyCommand(std::make_unique<AddSpeechSegmentCommand>(actorID, segment)))
		{
			return false;
		}

		// On success retrieve the id.
		id = dynamic_cast<AddSpeechSegmentCommand*>(m_CommandStack.back().get())->actorID;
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


	bool OCMProject::AdjustKeyframeTimestamp(ObjectIdentifier identifier, uint64 timestamp)
	{
		return ApplyCommand(std::make_unique<AdjustKeyframeTimestampCommand>(identifier, timestamp));
	}

	bool OCMProject::AdjustTimespanStartEnd(ObjectIdentifier identifier, uint64 start, uint64 end)
	{
		return ApplyCommand(std::make_unique<AdjustTimespanStartEndCommand>(identifier, start, end));
	}

	bool OCMProject::AdjustSpeechSegmentStartEnd(ObjectIdentifier identifier, uint64 start, uint64 end)
	{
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

	OCMMapRange<uint32, OCMActorData> OCMProject::Actors()
	{
		return OCMMapRange<uint32, OCMActorData>{ &m_ProjectData.actorData };
	}

	OCMConstMapRange<uint32, OCMActorData> OCMProject::Actors() const
	{
		return OCMConstMapRange < uint32, OCMActorData>{ &m_ProjectData.actorData };
	}


	OCMVectorRange<string> OCMProject::Labels()
	{
		return OCMVectorRange<string>{ &m_ProjectData.labels };
	}

	OCMConstVectorRange<string> OCMProject::Labels() const
	{
		return OCMConstVectorRange<string>{ &m_ProjectData.labels };
	}


	OCMVectorRange<KeyframeAnnotation> OCMProject::KeyframeAnnotations()
	{
		return OCMVectorRange<KeyframeAnnotation>{ &m_ProjectData.keyframeAnnotations };
	}

	OCMConstVectorRange<KeyframeAnnotation> OCMProject::KeyframeAnnotations() const
	{
		return OCMConstVectorRange<KeyframeAnnotation>{ &m_ProjectData.keyframeAnnotations };
	}


	OCMVectorRange<TimespanAnnotation> OCMProject::TimespanAnnotations()
	{
		return OCMVectorRange<TimespanAnnotation>{ &m_ProjectData.timespanAnnotations };
	}

	OCMConstVectorRange<TimespanAnnotation> OCMProject::TimespanAnnotations() const
	{
		return OCMConstVectorRange<TimespanAnnotation>{ &m_ProjectData.timespanAnnotations };
	}


	OCMVectorRange<SpeechSegment> OCMProject::SpeechSegments()
	{
		return OCMVectorRange<SpeechSegment>{ &m_ProjectData.speechSegments };
	}

	OCMConstVectorRange<SpeechSegment> OCMProject::SpeechSegments() const
	{
		return OCMConstVectorRange<SpeechSegment>{ &m_ProjectData.speechSegments };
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
		return string();
	}

}; // End of namespace app.