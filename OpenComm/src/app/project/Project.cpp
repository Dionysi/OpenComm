#include "Project.h"


namespace app
{

	Project::Project(ProjectData data)
		: m_ProjectData(data)
	{

	}

	std::unique_ptr<Project> Project::Create()
	{

		ProjectData data
		{
			string("OpenComm project"),
			{}
		};

		return std::unique_ptr<Project>(new Project(data));
	}

	std::unique_ptr<Project> Project::Create(string path)
	{
		// TODO: load data from project file from disk.
		return nullptr;
	}

	std::unique_ptr<Project> Project::Create(ProjectData data)
	{
		return std::unique_ptr<Project>(new Project(data));
	}

	Project::~Project()
	{
		// TODO: if the user has any unsaved data, back-up 
		// automatically in separate save-file.
	}

}; // End of namespace app.