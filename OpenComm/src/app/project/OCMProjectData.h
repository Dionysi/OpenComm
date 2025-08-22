#pragma once
#include "types.h"
#include <map>

namespace app
{

	struct OCMActorData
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
		uint32 actorID;

		/*
		* [Serialized]
		* Path to the participant's media.
		*/
		string mediaPath;
		/*
		* [Serialized]
		* Media playback offset.
		* 
		* <Note> maybe we should remove this member 
		* from the actor data since it is only used
		* for (de)serialization of a project. 
		* 
		* Whenever a user saves the project to disk,
		* the project can retrieve the playbackOffset
		* values from the MediaPlayerState and store
		* these in the save file. 
		* 
		* Leaving out this value may prevent issues
		* with correctly updating this value whenever
		* the user changes the playback offsets for
		* one of the actors, or that a user uses this
		* value to determine the playback offset while
		* it is not being updated correctly.
		* 
		* On the other hand, for the sake of clarity,
		* leaving in the value provides the users with 
		* a full picture of what the save file stores.
		*/
		uint64 playbackOffset; 

		/*
		* [Not serialized]
		* Unique ID used for identifying the corresponding media player.
		*/
		uint32 mediaPlayerID;
	};

	struct OCMProjectData
	{
		/*
		* [Serialized]
		* User-defined project name.
		*/
		string projectName;
		/*
		* [Serialized]
		* Data for each of the actors in the project.
		* Key: actor id.
		* Value: actor data.
		*/
		std::map<uint32, OCMActorData> actorData;

	}; // End of struct ProjectData.

}; // End of namespace app.