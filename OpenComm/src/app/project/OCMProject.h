#pragma once
#include "types.h"
#include <vector>
#include "OCMProjectData.h"

namespace app
{

	/*
	* Data structure containing the data required for adding an actor to the project.
	*/
	struct ActorCreateData
	{
		/*
		* Actor media path.
		*/
		string mediaPath;
		/*
		* Unique identifier for coupling an actor to a media player.
		*/
		uint32 mediaPlayerID;

	};

	/*
	* Data structure containing the data required to create a new project.
	*/
	struct ProjectCreateData
	{
		
		/*
		* Name for the new project.
		*/
		string projectName;

		/*
		* Data for adding actors to the new project.
		*/
		std::vector<ActorCreateData> actors;
	};

	class OCMProject
	{
		
	private:

		/*
		* Represents the data that is stored for a project.
		*/
		OCMProjectData m_ProjectData;

		/*
		* Construct a project from project data. 
		* Internal function only.
		*/
		OCMProject(OCMProjectData data);

		/*
		* Used to provide actors with their unique id's. 
		* This counter can only increase for project. For 
		* example, for a project with 4 actors, id's 0 to 
		* 3 are distributed. The actor with id 1 is removed.
		* When a new actor is being added to the project,
		* this actor is assigned ID number 4. 
		* 
		* We do this do ensure that relational annotations 
		* are always corresponding to the right actors. 
		*/
		uint32 m_NextActorID = 1;

	public:

		/*
		* Constructs an empty Project.
		* @param[in] createData				Creation data.
		*/
		static std::unique_ptr<OCMProject> Create(ProjectCreateData createData);
		/*
		* Constructs a project from a file. Whenever
		* the function fails, e.g. due to invalid file,
		* a nullptr is returned.
		* @param[in] path			Path to a valid project file.
		*/
		static std::unique_ptr<OCMProject> Load(string path);

		/*
		* Free's any allocated resources of the Project. Prompts the
		* user to save any unsaved changes to disk.
		*/
		~OCMProject();


		/*
		* Retrieve the project data for the project.
		*/
		OCMProjectData& GetProjectData();


	}; // End of class Project.

}; // End of namespace app.


