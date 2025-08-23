#include "OCMProject.h"
#include "app/utilities/StringUtils.h"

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

			actorData.label = StringUtils::ExtractFileNameFromUrl(actorCreateData.mediaPath);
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

	bool OCMProject::AddKeyframeAnnotation(uint32 actorID, KeyframeAnnotation& annotation, uint32& id)
	{
		// Adjust the annotation. 
		std::unique_ptr<AddKeyframeCommand> cmd = std::make_unique<AddKeyframeCommand>(actorID, annotation);
		return false;
	}

	OCMProjectData& OCMProject::GetProjectData()
	{
		return m_ProjectData;
	}

	OCMActorData* OCMProject::GetActorData(uint32 id)
	{
		if (m_ProjectData.actorData.find(id) == m_ProjectData.actorData.end())
		{
			return nullptr;
		}

		return &m_ProjectData.actorData[id];
	}

}; // End of namespace app.