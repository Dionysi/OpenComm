#pragma once
#include "types.h"
#include <vector>

namespace app
{

	struct ActorData
	{
		/*
		* Human friendly label for identifying the participant. 
		*/
		string label;
		/*
		* Unique participant id to discriminate between participants.
		*/
		uint32 id;

		/*
		* Path to the participant's media.
		*/
		string mediaPath;
		/*
		* Media playback offset.
		*/
		uint64 playbackOffset; 

	};

	struct ProjectData
	{
		/*
		* User-defined project name.
		*/
		string projectName;
		/*
		* Data for each of the actors in the project.
		*/
		std::vector<ActorData> actorData;

	}; // End of struct ProjectData.

}; // End of namespace app.