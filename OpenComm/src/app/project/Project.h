#pragma once
#include "types.h"
#include "ProjectData.h"

namespace app
{

	class Project
	{
		
	private:

		/*
		* Represents the data that is stored for a project.
		*/
		ProjectData m_ProjectData;

		/*
		* Construct a project from project data. 
		* Internal function only.
		*/
		Project(ProjectData data);

	public:

		/*
		* Constructs an empty Project.
		* @param[in] projectName			Name for the project.
		*/
		static std::unique_ptr<Project> Create();
		/*
		* Constructs a project from a file. Whenever
		* the function fails, e.g. due to invalid file,
		* a nullptr is returned.
		* @param[in] path			Path to a valid project file.
		*/
		static std::unique_ptr<Project> Create(string path);
		/*
		* Constructs a project from a project data struct.
		* Whenever the function fails for any reason, a nullptr
		* is returned.
		* @param[in] data			Project data.
		*/
		static std::unique_ptr<Project> Create(ProjectData data);

		/*
		* Free's any allocated resources of the Project. Prompts the
		* user to save any unsaved changes to disk.
		*/
		~Project();





	}; // End of class Project.

}; // End of namespace app.


