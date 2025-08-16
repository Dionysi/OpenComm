#pragma once
#include "types.h"
#include <vector>

namespace app
{

	struct ActorData
	{
		/*
		* [Serialized]
		* Human friendly label for identifying the participant. 
		*/
		string label;
		/*
		* [Serialized]
		* Unique participant id to discriminate between participants.
		*/
		uint32 participantID;

		/*
		* [Serialized]
		* Path to the participant's media.
		*/
		string mediaPath;
		/*
		* [Serialized]
		* Media playback offset.
		*/
		uint64 playbackOffset; 

		/*
		* [Not serialized]
		* Unique ID used for identifying the corresponding media player.
		*/
		uint32 mediaPlayerID;
	};

	struct ProjectData
	{
		/*
		* [Serialized]
		* User-defined project name.
		*/
		string projectName;
		/*
		* [Serialized]
		* Data for each of the actors in the project.
		*/
		std::vector<ActorData> actorData;

	}; // End of struct ProjectData.

}; // End of namespace app.