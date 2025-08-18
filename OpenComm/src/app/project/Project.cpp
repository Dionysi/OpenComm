#include "Project.h"
#include "app/utilities/StringUtils.h"

namespace app
{

	Project::Project(ProjectData data)
		: m_ProjectData(data)
	{
		// Retrieve largest actor id.
		uint32 maxActorID = UINT32_MAX;

		for (const auto& actor : data.actorData)
		{
			if (actor.actorID == UINT32_MAX)
			{
				continue;
			}

			if (actor.actorID > maxActorID || maxActorID == UINT32_MAX)
			{
				maxActorID = actor.actorID;
			}
		}

		// Set the next available actor id.
		if (maxActorID == UINT32_MAX)
		{
			m_NextActorID = 0;
		}
		else
		{
			m_NextActorID = maxActorID + 1;
		}

		// Assign id's to unassigned actors.
		for (auto& actor : data.actorData)
		{
			if (actor.actorID == UINT32_MAX)
			{
				actor.actorID = m_NextActorID++;
			}
		}
	}

	std::unique_ptr<Project> Project::Create(ProjectCreateData createData)
	{
		// Construct the project data.
		ProjectData data{};

		// Set project name.
		data.projectName = createData.projectName;

		// Go over each of the actors and add them to the project. 
		for (const ActorCreateData& actorCreateData : createData.actors)
		{
			
			ActorData actorData{};

			actorData.label = StringUtils::ExtractFileNameFromUrl(actorCreateData.mediaPath);
			actorData.actorID = UINT32_MAX;
			actorData.mediaPath = actorCreateData.mediaPath;
			actorData.mediaPlayerID = actorCreateData.mediaPlayerID;

			// Add actor to project.
			data.actorData.push_back(actorData);
		}

		return std::unique_ptr<Project>(new Project(data));
	}

	std::unique_ptr<Project> Project::Load(string path)
	{
		// TODO: load data from project file from disk.
		return nullptr;
	}

	Project::~Project()
	{
		// TODO: if the user has any unsaved data, back-up 
		// automatically in separate save-file.
	}

}; // End of namespace app.