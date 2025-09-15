#pragma once
#include "types.h"
#include <map>
#include <vector>

namespace app
{


	/*
	* Data structure containing the data required for adding an actor to the project.
	*/
	struct ActorCreateData
	{
		/*
		* User-defined label to identify the actor.
		*/
		string label;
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


	struct ObjectIdentifier
	{
		/*
		* ID of the object to identify; i.e., SpeechSegment,
		* KeyframeAnnotation, or TimespanAnnotation.
		*/
		uint32 id;
		/*
		* Unique actor identifier.
		*/
		uint32 actorID;
	};

	struct Annotation
	{
		/*
		* Unique annotation identifier.
		*/
		uint32 id;

		/*
		* Start of annotation in "local" time (i.e., ignoring the actor playback offset).
		*/
		int64 start;
		/*
		* End of annotation in "local" time (i.e., ignoring the actor playback offset).
		* Whenever the annotation should represent a single point in time - that is a 
		* keyframe - the end should equal the start value.
		*/
		int64 end;

		/*
		* Labels distinguish between different types of annotations.
		* The values that a label can receive is determined by the
		* available labels in the project data.
		*/
		string label;
		/*
		* A longer piece of text that may represent any type of data
		* set by the user.
		*/
		string description;
	};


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
		* Maintaining the playback offset for an actor
		* in the project, as well as in the media
		* players results in having to synchronize
		* between these two. This may cause problems where
		* these are not synchronized properly.
		*
		* On the other hand, for the sake of clarity,
		* leaving in the value provides the users with
		* a full picture of what the save file stores.
		* 
		* Also, for some GUI functions (for example,
		* in app/gui/annotation/overview/TimelineOverviewGui.h)
		* the offset is retrieved through the OCMActorData.
		* Removing this property from the struct requires some
		* minor overhaul for these GUIs.
		*
		*/
		int64 playbackOffset;

		/*
		* [Not serialized]
		* Unique ID used for identifying the corresponding media player.
		*/
		uint32 mediaPlayerID;

		/*
		* Stores annotations for the actor.
		* The project always stores these annotations sorted
		* based on the annotations' start member.
		*/
		std::vector<Annotation> annotations;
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
		/*
		* Labels that can be assigned to the annotations.
		*/
		std::vector<string> labels;

		/*
		* Stores annotations for the project.
		* The project always stores these annotations sorted
		* based on the annotations' start member.
		*/
		std::vector<Annotation> annotations;

		/*
		* Stores the object identifiers of the selected items.
		*/
		std::vector<ObjectIdentifier> selectedItems;

	}; // End of struct ProjectData.

}; // End of namespace app.