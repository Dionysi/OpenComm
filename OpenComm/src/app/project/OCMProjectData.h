#pragma once
#include "types.h"
#include <map>
#include <vector>
#include <nlohmann/json.hpp>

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
		/*
		* Actor GetVolume level.
		*/
		float32 volume;
		/*
		* Actor media player GetMuted.
		*/
		bool muted;
		/*
		* Media player playback offset.
		*/
		int64 playbackOffset;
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

		
		NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(ObjectIdentifier, id, actorID)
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

		NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(Annotation, id, start, end, label, description)
	};


	struct OCMActorData
	{
		/*
		* Human friendly label for identifying the participant.
		*/
		string label;
		/*
		* Unique participant id to discriminate between participants.
		*/
		uint32 actorID;

		// Media state parameters.

		/*
		* Path to the participant's media.
		*/
		string mediaPath = string("");
		/*
		* Media playback offset.
		*/
		int64 playbackOffset = 0;
		/*
		* Media playback GetVolume.
		*/
		float32 volume = 1.0f;
		/*
		* Indicates if the actor's media stream is GetMuted.
		*/
		bool muted = false;
		/*
		* Unique ID used for identifying the corresponding media player.
		*/
		uint32 mediaPlayerID = UINT32_MAX;

		/*
		* Stores annotations for the actor.
		* The project always stores these annotations sorted
		* based on the annotations' start member.
		*/
		std::vector<Annotation> annotations;

		NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(OCMActorData, label, actorID, mediaPath, playbackOffset, volume, muted, mediaPlayerID, annotations)
	};

	struct OCMProjectData
	{
		/*
		* User-defined project name.
		*/
		string projectName;

		/*
		* Master GetVolume level.
		*/
		float32 volume;

		/*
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
		* Colors corresponding to the project labels.
		*/
		std::map<string, uint32> labelColors;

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

		NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(OCMProjectData, projectName, volume, actorData, labels, labelColors, annotations, selectedItems)

	}; // End of struct ProjectData.


}; // End of namespace app.