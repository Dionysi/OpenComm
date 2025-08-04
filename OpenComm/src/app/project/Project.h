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


	public:

		/*
		* Creates an empty project.
		*/
		Project();
		/*
		* Load and create a project from disk.
		*/
		Project(string path);
		
		/*
		* Free's any allocated resources of the Project. Prompts the
		* user to save any unsaved changes to disk.
		*/
		~Project();





	}; // End of class Project.

}; // End of namespace app.


