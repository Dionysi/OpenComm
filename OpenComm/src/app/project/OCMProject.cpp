#include "OCMProject.h"
#include "app/utilities/StringUtils.h"

namespace app
{

	OCMProject::OCMProject(OCMProjectData data)
		: m_ProjectData(data)
	{
		// Retrieve largest actor id.
		uint32 maxActorID = UINT32_MAX;

		for (const auto& actor : m_ProjectData.actorData)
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
		for (auto& actor : m_ProjectData.actorData)
		{
			if (actor.actorID == UINT32_MAX)
			{
				actor.actorID = m_NextActorID++;
			}
		}
	}

	std::unique_ptr<OCMProject> OCMProject::Create(ProjectCreateData createData)
	{
		// Construct the project data.
		OCMProjectData data{};

		// Set project name.
		data.projectName = createData.projectName;

		// Go over each of the actors and add them to the project. 
		for (const ActorCreateData& actorCreateData : createData.actors)
		{
			
			OCMActorData actorData{};

			actorData.label = StringUtils::ExtractFileNameFromUrl(actorCreateData.mediaPath);
			actorData.actorID = UINT32_MAX;
			actorData.mediaPath = actorCreateData.mediaPath;
			actorData.mediaPlayerID = actorCreateData.mediaPlayerID;

			// Add actor to project.
			data.actorData.push_back(actorData);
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

	const OCMProjectData& OCMProject::GetProjectData()
	{
		return m_ProjectData;
	}

}; // End of namespace app.