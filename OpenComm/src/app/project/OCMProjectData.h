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

	/*
	* Represents a speech segment that was either automatically
	* detected by the speech-to-text system or imported by the
	* user.
	*/
	struct SpeechSegment
	{
		/*
		* Start of the speech segment in ms.
		*/
		int64 start;
		/*
			* End of the speech segment in ms.
			*/
		int64 end;

		/*
		* The text that was detected by the STT system.
		*/
		string text;

		/*
		* Unique speech segment identifier.
		*/
		uint32 id;
	};
	/*
	* General annotation data.
	*/
	struct AnnotationData
	{
		/*
		* Label distinguishing between different types of annotations.
		* This is always set to one of the labels in the project.
		*/
		string label;
		/*
		* Annotation description. Can contain any type of user data.
		*/
		string description;
	};
	/*
	* Annotation that represents a period of time.
	*/
	struct TimespanAnnotation
	{
		/*
		* Start of the annotation in ms.
		*/
		int64 start;
		/*
		* End of the annotation in ms.
		*/
		int64 end;

		/*
		* Annotation-type unspecific data.
		*/
		AnnotationData data;

		/*
		* Unique timespan annotation identifier.
		* Overriden by the project internally.
		*/
		uint32 id;
	};
	/*
	* Annotation that represents to a single point in time.
	*/
	struct KeyframeAnnotation
	{
		/*
		* Annotation timestamp.
		*/
		int64 timestamp;
		/*
		* Annotation-type unspecific data.
		*/
		AnnotationData data;

		/*
		* Unique keyframe annotation identifier.
		* Overriden by the project internally.
		*/
		uint32 id;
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
		*/
		int64 playbackOffset;

		/*
		* [Not serialized]
		* Unique ID used for identifying the corresponding media player.
		*/
		uint32 mediaPlayerID;

		/*
		* Stores the keyframe annotations for the actor.
		* The project always stores these annotations sorted
		* based on the annotations' timestamp member.
		*/
		std::vector<KeyframeAnnotation> keyframeAnnotations;
		/*
		* Stores the timespan annotations for the actor.
		* The project always stores these annotations
		* sorted based on the annotations' "start" member.
		*/
		std::vector<TimespanAnnotation> timespanAnnotations;
		/*
		* Stores the speech segments for the actor.
		* The project always stores speech segments sorted
		* based on the segments' start member.
		*/
		std::vector<SpeechSegment> speechSegments;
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
		* Stores the keyframe annotations for the project.
		* The project always stores these annotations sorted
		* based on the annotations' timestamp member.
		*/
		std::vector<KeyframeAnnotation> keyframeAnnotations;
		/*
		* Stores the timespan annotations for the project.
		* The project always stores these annotations
		* sorted based on the annotations' "start" member.
		*/
		std::vector<TimespanAnnotation> timespanAnnotations;
		/*
		* Stores the speech segments for the project.
		* The project always stores speech segments sorted
		* based on the segments' start member.
		*/
		std::vector<SpeechSegment> speechSegments;


		/*
		* Stores the identifiers of the selected keyframe annotations.
		*/
		std::vector<ObjectIdentifier> selectedKeyframeAnnotations;
		/*
		* Stores the identifiers of the selected timespan annotations.
		*/
		std::vector<ObjectIdentifier> selectedTimespanAnnotations;
		/*
		* Stores the identifiers of the selected speech segments.
		*/
		std::vector<ObjectIdentifier> selectedSpeechSegments;

	}; // End of struct ProjectData.

}; // End of namespace app.