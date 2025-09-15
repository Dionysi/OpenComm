#include "OCMProjectCommands.h"
#include <algorithm>
#include "app/utilities/StringUtils.h"


namespace app
{
	// Helpers for sorted insert.

	struct ByTimeThenIdKeyframeAnnotation
	{
		bool operator()(const KeyframeAnnotation& a, const KeyframeAnnotation& b) const {
			return (a.timestamp < b.timestamp) ||
				(a.timestamp == b.timestamp && a.id < b.id);
		}
	};

	struct ByTimeThenIdTimespanAnnotation
	{
		bool operator()(const TimespanAnnotation& a, const TimespanAnnotation& b) const {
			return (a.start < b.start) ||
				(a.start == b.start && a.end < b.end) ||
				(a.start == b.start && a.end == b.end && a.id < b.id);
		}
	};

	struct ByTimeThenIdSpeechSegment
	{
		bool operator()(const SpeechSegment& a, const SpeechSegment& b) const {
			return (a.start < b.start) ||
				(a.start == b.start && a.end < b.end) ||
				(a.start == b.start && a.end == b.end && a.id < b.id);
		}
	};

	// Helper function for insert/remove annotations/speech segments.
	// These functions discriminate between actors and the project itself
	// based on the passed actorID.

	/*
	* Insert a keyframe annotation into the project.
	*/
	bool InsertKeyframeAnnotation(uint32 actorID, KeyframeAnnotation annotation, OCMProjectData& projectData)
	{

		// Check if actor exists for the project.
		if (actorID > 0 && projectData.actorData.find(actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Retrieve the KEYFRAME annotations.

		// Fetch the correct data.
		std::vector<KeyframeAnnotation>& annotations =
			actorID > 0 ?
			projectData.actorData[actorID].keyframeAnnotations :			// Actor data.
			projectData.keyframeAnnotations;								// Project data.


		// Add the annotation to the project.
		auto it = std::lower_bound
		(
			annotations.begin(),
			annotations.end(),
			annotation,
			ByTimeThenIdKeyframeAnnotation{}
		);

		// Insert at the sorted place.
		annotations.insert(it, annotation);

		return true;
	}
	/*
	* Deletes a keyframe annotation from the project. On success, the 
	* deleted annotation is returned through the annotation parameter.
	* 
	*/
	bool DeleteKeyframeAnnotation(ObjectIdentifier identifier, OCMProjectData& projectData, KeyframeAnnotation& annotation)
	{
		// Check if actor exists for the project.
		if (identifier.actorID > 0 && projectData.actorData.find(identifier.actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Fetch the correct data.
		auto& annotations = identifier.actorID > 0 ?
			projectData.actorData[identifier.actorID].keyframeAnnotations :			// Project data.
			projectData.keyframeAnnotations;										// Actor data.

		// Check if we can find an annotation with the same id for the actor.
		auto it = std::find_if(annotations.begin(), annotations.end(), [&](const KeyframeAnnotation& v) { return v.id == identifier.id; });

		// Could not find annotation for actor.
		if (it == annotations.end())
		{
			return false;
		}

		// Set annotation out.
		annotation.id = it->id;
		annotation.timestamp = it->timestamp;
		annotation.data.description = it->data.description;
		annotation.data.label = it->data.label;

		// Erase the value from the project.
		annotations.erase(it);


		return true;
	}

	/*
	* Insert a timespan annotation into the project.
	*/
	bool InsertTimespanAnnotation(uint32 actorID, TimespanAnnotation annotation, OCMProjectData& projectData)
	{
		// Check if actor exists for the project.
		if (actorID > 0 && projectData.actorData.find(actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Retrieve the correct data.
		auto& annotations = actorID > 0 ?
			projectData.actorData[actorID].timespanAnnotations :			// Actor data.
			projectData.timespanAnnotations;								// Project data.

		// Add the annotation to the project.
		auto it = std::lower_bound
		(
			annotations.begin(),
			annotations.end(),
			annotation,
			ByTimeThenIdTimespanAnnotation{}
		);

		// Insert at the sorted place.
		annotations.insert(it, annotation);

		return true;
	}
	/*
	* Deletes a timespan annotation from the project. On success, the deleted annotation is returned through the
	* annotation parameter.
	*/
	bool DeleteTimespanAnnotation(ObjectIdentifier identifier, OCMProjectData& projectData, TimespanAnnotation& annotation)
	{
		// Check if actor exists for the project.
		if (identifier.actorID > 0 && projectData.actorData.find(identifier.actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Retrieve the correct data.
		auto& annotations = identifier.actorID > 0 ?
			projectData.actorData[identifier.actorID].timespanAnnotations :			// Actor data.
			projectData.timespanAnnotations;										// Project data.

		// Check if we can find an annotation with the same id for the actor.
		auto it = std::find_if(annotations.begin(), annotations.end(), [&](const TimespanAnnotation& v) { return v.id == identifier.id; });

		// Could not find annotation for actor.
		if (it == annotations.end())
		{
			return false;
		}

		// Set annotation out.
		annotation.id = it->id;
		annotation.start = it->start;
		annotation.end = it->end;
		annotation.data.description = it->data.description;
		annotation.data.label = it->data.label;

		// Erase the value from the project.
		annotations.erase(it);


		return true;
	}


	/*
	* Insert a speech segment into the project.
	*/
	bool InsertSpeechSegment(uint32 actorID, SpeechSegment segment, OCMProjectData& projectData)
	{
		// Check if actor exists for the project.
		if (actorID > 0 && projectData.actorData.find(actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Retrieve the correct data.
		auto& segments = actorID > 0 ?
			projectData.actorData[actorID].speechSegments :				// Actor data.
			projectData.speechSegments;									// Project data.

		// Add the segment to the project.
		auto it = std::lower_bound
		(
			segments.begin(),
			segments.end(),
			segment,
			ByTimeThenIdSpeechSegment{}
		);

		// Insert at the sorted place.
		segments.insert(it, segment);

		return true;
	}
	/*
	* Deletes a speech segment from the project. On success, the deleted segment is returned through the
	* segment parameter.
	*/
	bool DeleteSpeechSegment(ObjectIdentifier identifier, OCMProjectData& projectData, SpeechSegment& segment)
	{
		// Check if actor exists for the project.
		if (identifier.actorID > 0 && projectData.actorData.find(identifier.actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Retrieve the correct data.
		auto& segments = identifier.actorID > 0 ?
			projectData.actorData[identifier.actorID].speechSegments :				// Actor data.
			projectData.speechSegments;												// Project data.

		// Check if we can find an annotation with the same id for the actor.
		auto it = std::find_if(segments.begin(), segments.end(), [&](const SpeechSegment& v) { return v.id == identifier.id; });

		// Could not find annotation for actor.
		if (it == segments.end())
		{
			return false;
		}

		// Set annotation out.
		segment.id = it->id;
		segment.start = it->start;
		segment.end = it->end;
		segment.text = it->text;

		// Erase the value from the project.
		segments.erase(it);


		return true;
	}


	// Helper functions for setting properties. These functions 
	// discriminate between actors and the project itself based 
	// on the passed actorID.

	/*
	* Set the label for a keyframe annotation. On successfully changing the label, the old label is returned through
	* the oldLabel parameter.
	*/
	bool SetKeyframeLabel(ObjectIdentifier identifier, string label, OCMProjectData& projectData, string& oldLabel)
	{
		// Check if actor exists for the project.
		if (identifier.actorID > 0 && projectData.actorData.find(identifier.actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Search for the annotation.
		auto& annotations = identifier.actorID > 0 ?
			projectData.actorData[identifier.actorID].keyframeAnnotations :
			projectData.keyframeAnnotations;

		// Check if we can find an annotation with the same id for the actor.
		auto it = std::find_if(annotations.begin(), annotations.end(), [&](const KeyframeAnnotation& v) { return v.id == identifier.id; });

		// Could not find annotation for actor.
		if (it == annotations.end())
		{
			return false;
		}

		// Check if label is the same.
		if (it->data.label == label)
		{
			return false;
		}

		// Adjust the label.
		oldLabel = it->data.label;
		it->data.label = label;

		return true;
	}
	/*
	* Set the label for a timespan annotation. On successfully changing the label, the old label is returned through
	* the oldLabel parameter.
	*/
	bool SetTimespanLabel(ObjectIdentifier identifier, string label, OCMProjectData& projectData, string& oldLabel)
	{
		// Check if actor exists for the project.
		if (identifier.actorID > 0 && projectData.actorData.find(identifier.actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Search for the annotation.
		auto& annotations = identifier.actorID > 0 ?
			projectData.actorData[identifier.actorID].timespanAnnotations :
			projectData.timespanAnnotations;

		// Check if we can find an annotation with the same id for the actor.
		auto it = std::find_if(annotations.begin(), annotations.end(), [&](const TimespanAnnotation& v) { return v.id == identifier.id; });

		// Could not find annotation for actor.
		if (it == annotations.end())
		{
			return false;
		}

		// Check if label is the same.
		if (it->data.label == label)
		{
			return false;
		}

		// Adjust the label.
		oldLabel = it->data.label;
		it->data.label = label;

		return true;
	}


	/*
	* Set the description for a keyframe annotation. On successfully changing the description, the old description is returned through
	* the oldDescription parameter.
	*/
	bool SetKeyframeDescription(ObjectIdentifier identifier, string description, OCMProjectData& projectData, string& oldDescription)
	{
		// Check if actor exists for the project.
		if (identifier.actorID > 0 && projectData.actorData.find(identifier.actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Search for the annotation.
		auto& annotations = identifier.actorID > 0 ?
			projectData.actorData[identifier.actorID].keyframeAnnotations :
			projectData.keyframeAnnotations;

		// Check if we can find an annotation with the same id for the actor.
		auto it = std::find_if(annotations.begin(), annotations.end(), [&](const KeyframeAnnotation& v) { return v.id == identifier.id; });

		// Could not find annotation for actor.
		if (it == annotations.end())
		{
			return false;
		}

		// Check if description is the same.
		if (it->data.description == description)
		{
			return false;
		}

		// Adjust the description.
		oldDescription = it->data.description;
		it->data.description = description;

		return true;
	}
	/*
	* Set the description for a timespan annotation. On successfully changing the description, the old description is returned through
	* the oldDescription parameter.
	*/
	bool SetTimespanDescription(ObjectIdentifier identifier, string description, OCMProjectData& projectData, string& oldDescription)
	{
		// Check if actor exists for the project.
		if (identifier.actorID > 0 && projectData.actorData.find(identifier.actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Search for the annotation.
		auto& annotations = identifier.actorID > 0 ?
			projectData.actorData[identifier.actorID].timespanAnnotations :
			projectData.timespanAnnotations;

		// Check if we can find an annotation with the same id for the actor.
		auto it = std::find_if(annotations.begin(), annotations.end(), [&](const TimespanAnnotation& v) { return v.id == identifier.id; });

		// Could not find annotation for actor.
		if (it == annotations.end())
		{
			return false;
		}

		// Check if description is the same.
		if (it->data.description == description)
		{
			return false;
		}

		// Adjust the description.
		oldDescription = it->data.description;
		it->data.description = description;

		return true;
	}


	/*
	* Set the text for a speech segment. On successfully changing the text, the old text is returned through
	* the oldText parameter.
	*/
	bool SetSpeechSegmentText(ObjectIdentifier identifier, string text, OCMProjectData& projectData, string& oldText)
	{
		// Check if actor exists for the project.
		if (identifier.actorID > 0 && projectData.actorData.find(identifier.actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Search for the speech segment.
		auto& segments = identifier.actorID > 0 ?
			projectData.actorData[identifier.actorID].speechSegments :
			projectData.speechSegments;

		// Check if we can find an annotation with the same id for the actor.
		auto it = std::find_if(segments.begin(), segments.end(), [&](const SpeechSegment& v) { return v.id == identifier.id; });

		// Could not find annotation for actor.
		if (it == segments.end())
		{
			return false;
		}

		// Check if text is the same.
		if (it->text == text)
		{
			return false;
		}

		// Adjust the description.
		oldText = it->text;
		it->text = text;

		return true;
	}


	// Helper functions for adjusting timestamps.

	/*
	* Adjust the timestamp for a keyframe annotation. On success, the old timestamp is returned through oldTimestamp.
	*/
	bool AdjustKeyframeTimestamp(ObjectIdentifier identifier, int64 timestamp, OCMProjectData& projectData, int64& oldTimestamp)
	{
		// Check if actor exists for the project.
		if (identifier.actorID > 0 && projectData.actorData.find(identifier.actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Search for the annotation.
		auto& annotations = identifier.actorID > 0 ?
			projectData.actorData[identifier.actorID].keyframeAnnotations :
			projectData.keyframeAnnotations;

		// Check if we can find an annotation with the same id for the actor.
		auto it = std::find_if(annotations.begin(), annotations.end(), [&](const KeyframeAnnotation& v) { return v.id == identifier.id; });

		// Could not find annotation for actor.
		if (it == annotations.end())
		{
			return false;
		}

		// Check if description is the same.
		if (it->timestamp == timestamp)
		{
			return false;
		}

		// Adjust the description.
		oldTimestamp = it->timestamp;
		it->timestamp = timestamp;

		return true;
	}
	/*
	* Adjust the start and end for a timespan annotation. On success, the old start and end are returned through oldStart and oldEnd, accordingly.
	*/
	bool AdjustTimespanStartEnd(ObjectIdentifier identifier, int64 start, int64 end, OCMProjectData& projectData, int64& oldStart, int64& oldEnd)
	{
		// Check if actor exists for the project.
		if (identifier.actorID > 0 && projectData.actorData.find(identifier.actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Search for the annotation.
		auto& annotations = identifier.actorID > 0 ?
			projectData.actorData[identifier.actorID].timespanAnnotations :
			projectData.timespanAnnotations;

		// Check if we can find an annotation with the same id for the actor.
		auto it = std::find_if(annotations.begin(), annotations.end(), [&](const TimespanAnnotation& v) { return v.id == identifier.id; });

		// Could not find annotation for actor.
		if (it == annotations.end())
		{
			return false;
		}

		// Check if start and end are the same.
		if (it->start == start && it->end == end)
		{
			return false;
		}

		// Adjust the start and end.
		oldStart = it->start;
		oldEnd = it->end;

		it->start = start;
		it->end = end;

		return true;
	}
	/*
	* Adjust the start and end for a speech segment. On success, the old start and end are returned through oldStart and oldEnd, accordingly.
	*/
	bool AdjustSpeechSegmentStartEnd(ObjectIdentifier identifier, int64 start, int64 end, OCMProjectData& projectData, int64& oldStart, int64& oldEnd)
	{
		// Check if actor exists for the project.
		if (identifier.actorID > 0 && projectData.actorData.find(identifier.actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Search for the speech segment.
		auto& segments = identifier.actorID > 0 ?
			projectData.actorData[identifier.actorID].speechSegments :
			projectData.speechSegments;

		// Check if we can find an annotation with the same id for the actor.
		auto it = std::find_if(segments.begin(), segments.end(), [&](const SpeechSegment& v) { return v.id == identifier.id; });

		// Could not find annotation for actor.
		if (it == segments.end())
		{
			return false;
		}

		// Check if start and end are the same.
		if (it->start == start && it->end == end)
		{
			return false;
		}

		// Adjust the description.
		oldStart = it->start;
		oldEnd = it->end;

		it->start = start;
		it->end = end;

		return true;
	}


	// Helper functions for adjusting actor data.

	/*
	* Set the label for an actor. On success, the old actor label is returned through the oldLabel parameter.
	*/
	bool SetActorLabel(uint32 actorID, string label, OCMProjectData& projectData, string& oldLabel)
	{
		if (projectData.actorData.find(actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Check if label is the same.
		if (projectData.actorData[actorID].label == label)
		{
			return false;
		}

		// Adjust actor label.
		oldLabel = projectData.actorData[actorID].label;
		projectData.actorData[actorID].label = label;

		return true;
	}
	/*
	* Set the media path for an actor. On success, the old media path is returned through the oldMediaPath parameter.
	*/
	bool SetActorMediaPath(uint32 actorID, string mediaPath, OCMProjectData& projectData, string& oldMediaPath)
	{
		if (projectData.actorData.find(actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Check if label is the same.
		if (projectData.actorData[actorID].mediaPath == mediaPath)
		{
			return false;
		}

		// Adjust actor label.
		oldMediaPath = projectData.actorData[actorID].mediaPath;
		projectData.actorData[actorID].mediaPath = mediaPath;

		return true;
	}
	/*
	* Set the media player id for an actor. On success, the old media player id is returned through the oldMediaPlayerID parameter.
	*/
	bool SetActorMediaPlayerID(uint32 actorID, uint32 mediaPlayerID, OCMProjectData& projectData, uint32& oldMediaPlayerID)
	{
		if (projectData.actorData.find(actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Check if the media player id is the same.
		if (projectData.actorData[actorID].mediaPlayerID == mediaPlayerID)
		{
			return false;
		}

		// Adjust the media player id..
		oldMediaPlayerID = projectData.actorData[actorID].mediaPlayerID;
		projectData.actorData[actorID].mediaPlayerID = mediaPlayerID;

		return true;
	}


	// Helper function for adjusting project properties.

	/*
	* Adjust the name of the project. On success the old project name is returned through the parameters.
	*/
	bool SetProjectName(string projectName, OCMProjectData& projectData, string& oldProjectName)
	{
		oldProjectName = projectData.projectName;
		projectData.projectName = projectName;

		return true;
	}
	/*
	* Add a label to the project. If the new label already exists, the label is post-fixed
	* with a number. For example, if newLabel is set to "new" and this label already
	* exists, the label "new-0" is added. If "new-0" also existed, "new-1" is added, etc.
	* In this case, the new label name is returned through the parameters.
	* @param[in] index					Index of the position to insert the label. If set to -1, 
	*									the label is inserted at the end of the list.
	*/
	bool AddProjectLabel(string& label, OCMProjectData& projectData, int32 index = -1)
	{

		// Try to add the label to the project. Whenever the label exist in
		// the project we add a postfix and try again until a valid label is
		// found.

		uint32 i = 0;
		StringUtils::StripZeroTermination(label);
		string _label = label;

		while (true)
		{
			// Safeguard for infinite loop. This situation
			// should basically be impossible to reach, unless
			// a user adds 1000 labels with incrementing postfixes.
			if (i > 1000) return false;

			// Search for the project label in the project data.
			auto it = std::find(projectData.labels.begin(), projectData.labels.end(), _label);

			// Label does not exist, add to the project.
			if (it == projectData.labels.end())
			{
				// Check the position where the label should be inserted.
				if (index < 0 || index >= projectData.labels.size())
				{
					projectData.labels.push_back(_label);
				}
				// Insert at position.
				else
				{
					projectData.labels.insert(projectData.labels.begin() + index, _label);
				}

				label = _label;
				return true;
			}

			// Add postfix and try again.
			_label = label + "-" + std::to_string(i++);
		}

		// We should not be able to reach here.
		return false;
	}
	/*
	* Remove a label from the project.
	* @param[out] index					Position of the label in the list on removal.
	*/
	bool RemoveProjectLabel(string label, OCMProjectData& projectData, int32& index)
	{
		StringUtils::StripZeroTermination(label);
		// Search for the project label in the project data.
		auto it = std::find(projectData.labels.begin(), projectData.labels.end(), label);

		// Label does not exist..
		if (it == projectData.labels.end())
		{
			return false;
		}

		// Store index (before removing!)
		index = it - projectData.labels.begin();

		// Remove label.
		projectData.labels.erase(it);

		return true;
	}
	/*
	* Rename an existing label in the project. If the new label already exists, the label is post-fixed
	* with a number. For example, if newLabel is set to "new" and this label already * exists, the label
	* "new-0" is added. If "new-0" also existed, "new-1" is added, etc. In this case, the new label name
	* is returned through the parameters.
	*/
	bool RenameProjectLabel(string oldLabel, string& newLabel, OCMProjectData& projectData)
	{
		StringUtils::StripZeroTermination(oldLabel);
		StringUtils::StripZeroTermination(newLabel);

		if (oldLabel == newLabel) return false;

		// Check if the old label exists in the project.
		auto it = std::find(projectData.labels.begin(), projectData.labels.end(), oldLabel);

		// Label not found.
		if (it == projectData.labels.end())
		{
			return false;
		}

		// Rename the label. Whenever the new label already exist in the 
		// project, we add a postfix and try again until a valid label is
		// found.
		uint32 i = 0;
		string _label = newLabel;

		while (true)
		{
			// Safeguard for infinite loop. This situation
			// should basically be impossible to reach, unless
			// a user adds 1000 labels with incrementing postfixes.
			if (i > 1000) return false;

			// Search for the project label in the project data.
			auto it = std::find(projectData.labels.begin(), projectData.labels.end(), _label);

			// Label does not exist, add to the project.
			if (it == projectData.labels.end())
			{
				newLabel = _label;
				break;
			}

			// Add postfix and try again.
			_label = newLabel + "-" + std::to_string(i++);
		}

		// Adjust the label in the project.
		*it = newLabel;

		// Update the labels for each of the annotations for each of the actors in the project.
		for (auto& kv : projectData.actorData)
		{
			for (auto& annotation : kv.second.keyframeAnnotations)
			{
				if (annotation.data.label == oldLabel)
				{
					annotation.data.label = newLabel;
				}
			}

			for (auto& annotation : kv.second.timespanAnnotations)
			{
				if (annotation.data.label == oldLabel)
				{
					annotation.data.label = newLabel;
				}
			}
		}

		return true;
	}


	// Helper functions for removing a label from annotations.

	/*
	* Removes the given label from each actor. For each removed label, an object identifier is returned
	* for undo/redo purposes.
	*/
	std::vector<ObjectIdentifier> RemoveLabelFromKeyframeAnnotations(string label, OCMProjectData& projectData)
	{
		std::vector<ObjectIdentifier> identifiers;

		// Update the labels for each of the annotations for each of the actors in the project.
		for (auto& kv : projectData.actorData)
		{
			for (auto& annotation : kv.second.keyframeAnnotations)
			{
				if (annotation.data.label == label)
				{
					annotation.data.label.clear();

					identifiers.push_back({ annotation.id, kv.first });
				}
			}
		}

		// Update the labels for the project.
		for (auto& annotation : projectData.keyframeAnnotations)
		{
			if (annotation.data.label == label)
			{
				annotation.data.label.clear();
				identifiers.push_back({ annotation.id, 0 });
			}
		}


		return identifiers;
	}
	/*
	* Removes the given label from each actor. For each removed label, an object identifier is returned
	* for undo/redo purposes.
	*/
	std::vector<ObjectIdentifier> RemoveLabelFromTimespanAnnotations(string label, OCMProjectData& projectData)
	{
		std::vector<ObjectIdentifier> identifiers;

		// Update the labels for each of the annotations for each of the actors in the project.
		for (auto& kv : projectData.actorData)
		{

			for (auto& annotation : kv.second.timespanAnnotations)
			{
				if (annotation.data.label == label)
				{
					annotation.data.label.clear();

					identifiers.push_back({ annotation.id, kv.first });
				}
			}
		}

		// Update the labels for the project.
		for (auto& annotation : projectData.timespanAnnotations)
		{
			if (annotation.data.label == label)
			{
				annotation.data.label.clear();
				identifiers.push_back({ annotation.id, 0 });
			}
		}

		return identifiers;
	}



	// Helper functions for selecting items.

	/*
	* Insert an identifier sorted into the list of identifiers.
	* @param[in] identfieir				ID to insert.
	* @param[in] ids					List to insert the id in.
	*/
	void SelectItem(ObjectIdentifier identifier, std::vector<ObjectIdentifier>* ids)
	{
		// Find the insertion position in the vector.
		auto it = std::lower_bound
		(
			ids->begin(),
			ids->end(),
			identifier,
			[](const ObjectIdentifier& a, const ObjectIdentifier& b)
			{
				return a.id < b.id;
			}
		);

		// Insert at the sorted place.
		ids->insert(it, identifier);
	}
	/*
	* Remove the given id from the list of identifiers.
	* @param[in] identifier				The id to remove from the list.
	* @param[in] ids					The list of ids to remove the id from.
	* @returns							True if the id was removed. False if the id could not be found.
	*/
	bool DeselectItem(ObjectIdentifier identifier, std::vector<ObjectIdentifier>* ids)
	{
		// Check if id was previously selected.
		auto it = std::find_if
		(
			ids->begin(),
			ids->end(),
			[&](const ObjectIdentifier& a)
			{
				return a.id == identifier.id && a.actorID == identifier.actorID;
			}
		);

		if (it == ids->end()) return false;

		ids->erase(it);
		return true;
	}


	// Helper function for inserting label at position.

	/*
	* Move an existing label from its current position to the new position.
	*/
	bool MoveLabel(std::vector<string>& labels, int32 labelIndex, int32 newLabelIndex)
	{
		// Check for valid label indices.
		if (labelIndex <= 0 || labelIndex >= labels.size()) return false;
		if (newLabelIndex <= 0 || newLabelIndex > labels.size()) return false;
		if (labelIndex == newLabelIndex) return false;

		// Remove the label from the list.
		string label = labels[labelIndex];
		labels.erase(labels.begin() + labelIndex);

		// Insert the label in the right position.
		labels.insert(labels.begin() + newLabelIndex, label);

		return true;
	}


	// Command implementations.

	bool CommandChainStart::Apply(OCMProjectData& projectData)
	{
		return true;
	}

	bool CommandChainStart::Revert(OCMProjectData& projectData)
	{
		return true;
	}


	bool CommandChainEnd::Apply(OCMProjectData& projectData)
	{
		return true;
	}

	bool CommandChainEnd::Revert(OCMProjectData& projectData)
	{
		return true;
	}


	AddKeyframeCommand::AddKeyframeCommand(uint32 actorID, KeyframeAnnotation annotation)
		: actorID(actorID), annotation(annotation)
	{

	}

	bool AddKeyframeCommand::Apply(OCMProjectData& projectData)
	{
		return InsertKeyframeAnnotation(actorID, annotation, projectData);
	}

	bool AddKeyframeCommand::Revert(OCMProjectData& projectData)
	{
		KeyframeAnnotation _annotation;
		return DeleteKeyframeAnnotation({ annotation.id, actorID }, projectData, _annotation);
	}



	AddTimespanCommand::AddTimespanCommand(uint32 actorID, TimespanAnnotation annotation)
		: actorID(actorID), annotation(annotation)
	{
	}

	bool AddTimespanCommand::Apply(OCMProjectData& projectData)
	{
		return InsertTimespanAnnotation(actorID, annotation, projectData);
	}

	bool AddTimespanCommand::Revert(OCMProjectData& projectData)
	{
		TimespanAnnotation _annotation;
		return DeleteTimespanAnnotation({ annotation.id, actorID }, projectData, _annotation);
	}



	AddSpeechSegmentCommand::AddSpeechSegmentCommand(uint32 actorID, SpeechSegment segment)
		: actorID(actorID), segment(segment)
	{
	}

	bool AddSpeechSegmentCommand::Apply(OCMProjectData& projectData)
	{
		return InsertSpeechSegment(actorID, segment, projectData);
	}

	bool AddSpeechSegmentCommand::Revert(OCMProjectData& projectData)
	{
		SpeechSegment _segment;
		return DeleteSpeechSegment({ segment.id, actorID }, projectData, _segment);
	}



	DeleteKeyFrameCommand::DeleteKeyFrameCommand(ObjectIdentifier identifier)
		: identifier(identifier)
	{
	}

	bool DeleteKeyFrameCommand::Apply(OCMProjectData& projectData)
	{
		return DeleteKeyframeAnnotation(identifier, projectData, annotation);
	}

	bool DeleteKeyFrameCommand::Revert(OCMProjectData& projectData)
	{
		return InsertKeyframeAnnotation(identifier.actorID, annotation, projectData);
	}



	DeleteTimespanCommand::DeleteTimespanCommand(ObjectIdentifier identifier)
		: identifier(identifier)
	{
	}

	bool DeleteTimespanCommand::Apply(OCMProjectData& projectData)
	{
		return DeleteTimespanAnnotation(identifier, projectData, annotation);
	}

	bool DeleteTimespanCommand::Revert(OCMProjectData& projectData)
	{
		return InsertTimespanAnnotation(identifier.actorID, annotation, projectData);
	}



	DeleteSpeechSegmentCommand::DeleteSpeechSegmentCommand(ObjectIdentifier identifier)
		: identifier(identifier)
	{
	}

	bool DeleteSpeechSegmentCommand::Apply(OCMProjectData& projectData)
	{
		return DeleteSpeechSegment(identifier, projectData, segment);
	}

	bool DeleteSpeechSegmentCommand::Revert(OCMProjectData& projectData)
	{
		return InsertSpeechSegment(identifier.actorID, segment, projectData);
	}



	SetKeyframeLabelCommand::SetKeyframeLabelCommand(ObjectIdentifier identifier, string label)
		: identifier(identifier), label(label)
	{
	}

	bool SetKeyframeLabelCommand::Apply(OCMProjectData& projectData)
	{
		return SetKeyframeLabel(identifier, label, projectData, oldLabel);
	}

	bool SetKeyframeLabelCommand::Revert(OCMProjectData& projectData)
	{
		return SetKeyframeLabel(identifier, oldLabel, projectData, label);
	}



	SetTimespanLabelCommand::SetTimespanLabelCommand(ObjectIdentifier identifier, string label)
		: identifier(identifier), label(label)
	{
	}

	bool SetTimespanLabelCommand::Apply(OCMProjectData& projectData)
	{
		return SetTimespanLabel(identifier, label, projectData, oldLabel);
	}

	bool SetTimespanLabelCommand::Revert(OCMProjectData& projectData)
	{
		return SetTimespanLabel(identifier, oldLabel, projectData, label);
	}



	SetKeyframeDescriptionCommand::SetKeyframeDescriptionCommand(ObjectIdentifier identifier, string description)
		: identifier(identifier), description(description)
	{
	}

	bool SetKeyframeDescriptionCommand::Apply(OCMProjectData& projectData)
	{
		return SetKeyframeDescription(identifier, description, projectData, oldDescription);
	}

	bool SetKeyframeDescriptionCommand::Revert(OCMProjectData& projectData)
	{
		return SetKeyframeDescription(identifier, oldDescription, projectData, description);
	}



	SetTimespanDescriptionCommand::SetTimespanDescriptionCommand(ObjectIdentifier identifier, string description)
		: identifier(identifier), description(description)
	{
	}

	bool SetTimespanDescriptionCommand::Apply(OCMProjectData& projectData)
	{
		return SetTimespanDescription(identifier, description, projectData, oldDescription);
	}

	bool SetTimespanDescriptionCommand::Revert(OCMProjectData& projectData)
	{
		return SetTimespanDescription(identifier, oldDescription, projectData, description);
	}



	SetSpeechSegmentTextCommand::SetSpeechSegmentTextCommand(ObjectIdentifier identifier, string text)
		: identifier(identifier), text(text)
	{
	}

	bool SetSpeechSegmentTextCommand::Apply(OCMProjectData& projectData)
	{
		return SetSpeechSegmentText(identifier, text, projectData, oldText);
	}

	bool SetSpeechSegmentTextCommand::Revert(OCMProjectData& projectData)
	{
		return SetSpeechSegmentText(identifier, oldText, projectData, text);
	}



	AdjustKeyframeTimestampCommand::AdjustKeyframeTimestampCommand(ObjectIdentifier identifier, int64 timestamp)
		: identifier(identifier), timestamp(timestamp)
	{
	}

	bool AdjustKeyframeTimestampCommand::Apply(OCMProjectData& projectData)
	{
		return AdjustKeyframeTimestamp(identifier, timestamp, projectData, oldTimestamp);
	}

	bool AdjustKeyframeTimestampCommand::Revert(OCMProjectData& projectData)
	{
		return AdjustKeyframeTimestamp(identifier, oldTimestamp, projectData, timestamp);
	}



	AdjustTimespanStartEndCommand::AdjustTimespanStartEndCommand(ObjectIdentifier identifier, int64 start, int64 end)
		: identifier(identifier), start(start), end(end)
	{
	}

	bool AdjustTimespanStartEndCommand::Apply(OCMProjectData& projectData)
	{
		return AdjustTimespanStartEnd(identifier, start, end, projectData, oldStart, oldEnd);
	}

	bool AdjustTimespanStartEndCommand::Revert(OCMProjectData& projectData)
	{
		return AdjustTimespanStartEnd(identifier, oldStart, oldEnd, projectData, start, end);
	}



	AdjustSpeechSegmentStartEndCommand::AdjustSpeechSegmentStartEndCommand(ObjectIdentifier identifier, int64 start, int64 end)
		: identifier(identifier), start(start), end(end)
	{
	}

	bool AdjustSpeechSegmentStartEndCommand::Apply(OCMProjectData& projectData)
	{
		return AdjustSpeechSegmentStartEnd(identifier, start, end, projectData, oldStart, oldEnd);
	}

	bool AdjustSpeechSegmentStartEndCommand::Revert(OCMProjectData& projectData)
	{
		return AdjustSpeechSegmentStartEnd(identifier, oldStart, oldEnd, projectData, start, end);
	}



	SetActorLabelCommand::SetActorLabelCommand(uint32 actorID, string label)
		: actorID(actorID), label(label)
	{
	}

	bool SetActorLabelCommand::Apply(OCMProjectData& projectData)
	{
		return SetActorLabel(actorID, label, projectData, oldLabel);
	}

	bool SetActorLabelCommand::Revert(OCMProjectData& projectData)
	{
		return SetActorLabel(actorID, oldLabel, projectData, label);
	}



	SetActorMediaPathCommand::SetActorMediaPathCommand(uint32 actorID, string mediaPath)
		: actorID(actorID), mediaPath(mediaPath)
	{
	}

	bool SetActorMediaPathCommand::Apply(OCMProjectData& projectData)
	{
		return SetActorMediaPath(actorID, mediaPath, projectData, oldMediaPath);
	}

	bool SetActorMediaPathCommand::Revert(OCMProjectData& projectData)
	{
		return SetActorMediaPath(actorID, oldMediaPath, projectData, mediaPath);
	}



	SetActorMediaPlayerIDCommand::SetActorMediaPlayerIDCommand(uint32 actorID, uint32 mediaPlayerID)
		: actorID(actorID), mediaPlayerID(mediaPlayerID)
	{
	}

	bool SetActorMediaPlayerIDCommand::Apply(OCMProjectData& projectData)
	{
		return SetActorMediaPlayerID(actorID, mediaPlayerID, projectData, oldMediaPlayerID);
	}

	bool SetActorMediaPlayerIDCommand::Revert(OCMProjectData& projectData)
	{
		return SetActorMediaPlayerID(actorID, oldMediaPlayerID, projectData, mediaPlayerID);
	}



	SetProjectNameCommand::SetProjectNameCommand(string projectName)
		: projectName(projectName)
	{
	}

	bool SetProjectNameCommand::Apply(OCMProjectData& projectData)
	{
		return SetProjectName(projectName, projectData, oldProjectName);
	}

	bool SetProjectNameCommand::Revert(OCMProjectData& projectData)
	{
		return SetProjectName(oldProjectName, projectData, projectName);
	}



	AddLabelCommand::AddLabelCommand(string label)
		: label(label)
	{
	}

	bool AddLabelCommand::Apply(OCMProjectData& projectData)
	{
		return AddProjectLabel(label, projectData);
	}

	bool AddLabelCommand::Revert(OCMProjectData& projectData)
	{
		// Usually when we remove a project label, we must ensure that
		// the label is also removed from any actor's annotations in the
		// project. However since we remove the label in the revert action
		// of the AddLabelCommand, we may assume that none of the actors 
		// was assigned the new label previously to adding the label to the
		// project. 
		int32 dummy;
		return RemoveProjectLabel(label, projectData, dummy);
	}



	RemoveLabelCommand::RemoveLabelCommand(string label)
		: label(label)
	{

	}

	bool RemoveLabelCommand::Apply(OCMProjectData& projectData)
	{
		// Try to remove the label from the project.
		if (!RemoveProjectLabel(label, projectData, index))
		{
			return false;
		}

		// Remove the deleted label from any annotation in the project.
		removedKeyframeLabels = RemoveLabelFromKeyframeAnnotations(label, projectData);
		removedTimespanLabels = RemoveLabelFromTimespanAnnotations(label, projectData);

		return true;
	}

	bool RemoveLabelCommand::Revert(OCMProjectData& projectData)
	{
		// Try to add the label to the project.
		if (!AddProjectLabel(label, projectData, index))
		{
			return false;
		}

		// Restore the labels from the annotations in the project.
		string dummy;
		for (ObjectIdentifier& identifier : removedKeyframeLabels)
		{
			SetKeyframeLabel(identifier, label, projectData, dummy);
		}
		for (ObjectIdentifier& identifier : removedTimespanLabels)
		{
			SetTimespanLabel(identifier, label, projectData, dummy);
		}

		return true;
	}



	RenameLabelCommand::RenameLabelCommand(string oldLabel, string newLabel)
		: oldLabel(oldLabel), newLabel(newLabel)
	{
	}

	bool RenameLabelCommand::Apply(OCMProjectData& projectData)
	{
		return RenameProjectLabel(oldLabel, newLabel, projectData);
	}

	bool RenameLabelCommand::Revert(OCMProjectData& projectData)
	{
		return RenameProjectLabel(newLabel, oldLabel, projectData);
	}



	AddActorCommand::AddActorCommand(ActorCreateData actorCreateData)
		: actorCreateData(actorCreateData)
	{
	}

	bool AddActorCommand::Apply(OCMProjectData& projectData)
	{
		// TODO.
		return false;
	}

	bool AddActorCommand::Revert(OCMProjectData& projectData)
	{
		// TODO.
		return false;
	}



	RemoveActorCommand::RemoveActorCommand(uint32 actorID)
		: actorID(actorID)
	{
	}

	bool RemoveActorCommand::Apply(OCMProjectData& projectData)
	{
		// TODO.
		return false;
	}

	bool RemoveActorCommand::Revert(OCMProjectData& projectData)
	{
		// TODO.
		return false;
	}



	SelectItemCommand::SelectItemCommand(ObjectIdentifier identifier)
		: identifier(identifier)
	{

	}

	bool SelectItemCommand::Apply(OCMProjectData& projectData)
	{
		SelectItem(identifier, &projectData.selectedItems);

		return true;
	}

	bool SelectItemCommand::Revert(OCMProjectData& projectData)
	{
		return DeselectItem(identifier, &projectData.selectedItems);
	}



	DeselectItemCommand::DeselectItemCommand(ObjectIdentifier identifier)
		: identifier(identifier)
	{
	}

	bool DeselectItemCommand::Apply(OCMProjectData& projectData)
	{
		return DeselectItem(identifier, &projectData.selectedItems);
	}

	bool DeselectItemCommand::Revert(OCMProjectData& projectData)
	{
		SelectItem(identifier, &projectData.selectedItems);

		return true;
	}



	SwapLabelPositionsCommand::SwapLabelPositionsCommand(string a, string b)
		: a(a), b(b)
	{
	}

	bool SwapLabelPositionsCommand::Apply(OCMProjectData& projectData)
	{
		// Find labels in project.
		auto ita = std::find(projectData.labels.begin(), projectData.labels.end(), a);
		auto itb = std::find(projectData.labels.begin(), projectData.labels.end(), b);

		// Either of the labels were not found.
		if (ita == projectData.labels.end() || itb == projectData.labels.end())
		{
			return false;
		}

		// Check if either label is the first label in the project.
		// It is not allowed to move the default label position in the project.
		if (ita == projectData.labels.begin() || itb == projectData.labels.begin())
		{
			return false;
		}

		// Swap labels in the vector.
		std::iter_swap(ita, itb);

		return true;
	}

	bool SwapLabelPositionsCommand::Revert(OCMProjectData& projectData)
	{
		// Revert is same functionality as apply, we search based on labels passed
		// through the constructor and swap indices if both labels are present.
		return Apply(projectData);
	}


	MoveLabelPositionCommand::MoveLabelPositionCommand(int32 labelIndex, int32 newLabelIndex)
		: labelIndex(labelIndex), newLabelIndex(newLabelIndex)
	{
	}

	bool MoveLabelPositionCommand::Apply(OCMProjectData& projectData)
	{
		return MoveLabel(projectData.labels, labelIndex, newLabelIndex);
	}

	bool MoveLabelPositionCommand::Revert(OCMProjectData& projectData)
	{
		return MoveLabel(projectData.labels, newLabelIndex, labelIndex);
	}

}; // End of namespace app.