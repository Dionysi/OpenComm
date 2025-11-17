#include "OCMProjectCommands.h"
#include <algorithm>
#include "app/utilities/StringUtils.h"
#include "core/debug/Log.h"


namespace app
{
	// Helpers for sorted insert.

	struct ByTimeThenIdAnnotation
	{
		bool operator()(const Annotation& a, const Annotation& b) const {
			return (a.start < b.start) ||
				(a.start == b.start && a.end < b.end) ||
				(a.start == b.start && a.end == b.end && a.id < b.id);
		}
	};

	// Helper function for insert/remove annotations/speech segments.
	// These functions discriminate between actors and the project itself
	// based on the passed actorID.

	/*
	* Insert an annotation in the project, sorted.
	*/
	bool InsertAnnotation(uint32 actorID, Annotation annotation, OCMProjectData& projectData)
	{
		// Check if actor exists for the project.
		if (actorID > 0 && projectData.actorData.find(actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Fetch the correct data.
		std::vector<Annotation>& annotations =
			actorID > 0 ?
			projectData.actorData[actorID].annotations :			// Actor data.
			projectData.annotations;								// Project data.

		// Add the annotation to the project.
		auto it = std::lower_bound
		(
			annotations.begin(),
			annotations.end(),
			annotation,
			ByTimeThenIdAnnotation{}
		);

		// Insert at the sorted place.
		annotations.insert(it, annotation);

		return true;
	}
	/*
	* Deletes an annotation from the project. On success, the deleted annotation is returned through the annotation parameter.
	*/
	bool DeleteAnnotation(ObjectIdentifier identifier, OCMProjectData& projectData, Annotation& annotation)
	{
		// Check if actor exists for the project.
		if (identifier.actorID > 0 && projectData.actorData.find(identifier.actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Fetch the correct data.
		auto& annotations = identifier.actorID > 0 ?
			projectData.actorData[identifier.actorID].annotations :			// Project data.
			projectData.annotations;										// Actor data.

		// Check if we can find an annotation with the same id for the actor.
		auto it = std::find_if(annotations.begin(), annotations.end(), [&](const Annotation& v) { return v.id == identifier.id; });

		// Could not find annotation for actor.
		if (it == annotations.end())
		{
			return false;
		}

		// Set annotation out.
		annotation.id = it->id;
		annotation.start = it->start;
		annotation.end = it->end;
		annotation.description = it->description;
		annotation.label = it->label;

		// Erase the value from the project.
		annotations.erase(it);


		return true;
	}

	// Helper functions for setting properties. These functions 
	// discriminate between actors and the project itself based 
	// on the passed actorID.

	/*
	* Set the label for an annotation. On successfully changing the label, the old label is returned through
	* the oldLabel parameter.
	*/
	bool SetAnnotationLabel(ObjectIdentifier identifier, string label, OCMProjectData& projectData, string& oldLabel)
	{
		// Check if actor exists for the project.
		if (identifier.actorID > 0 && projectData.actorData.find(identifier.actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Search for the annotation.
		auto& annotations = identifier.actorID > 0 ?
			projectData.actorData[identifier.actorID].annotations :
			projectData.annotations;

		// Check if we can find an annotation with the same id for the actor.
		auto it = std::find_if(annotations.begin(), annotations.end(), [&](const Annotation& v) { return v.id == identifier.id; });

		// Could not find annotation for actor.
		if (it == annotations.end())
		{
			return false;
		}

		// Check if label is the same.
		if (it->label == label)
		{
			return false;
		}

		// Adjust the label.
		oldLabel = it->label;
		it->label = label;

		return true;
	}
	/*
	* Set the description for an annotation. On successfully changing the description, the old description is returned through
	* the oldDescription parameter.
	*/
	bool SetAnnotationDescription(ObjectIdentifier identifier, string description, OCMProjectData& projectData, string& oldDescription)
	{
		// Check if actor exists for the project.
		if (identifier.actorID > 0 && projectData.actorData.find(identifier.actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Search for the annotation.
		auto& annotations = identifier.actorID > 0 ?
			projectData.actorData[identifier.actorID].annotations :
			projectData.annotations;

		// Check if we can find an annotation with the same id for the actor.
		auto it = std::find_if(annotations.begin(), annotations.end(), [&](const Annotation& v) { return v.id == identifier.id; });

		// Could not find annotation for actor.
		if (it == annotations.end())
		{
			return false;
		}

		// Check if description is the same.
		if (it->description == description)
		{
			return false;
		}

		// Adjust the description.
		oldDescription = it->description;
		it->description = description;

		return true;
	}

	/*
	* Adjust the timestamp for an annotation. On success, the old start and end are returned through oldStart and oldEnd.
	*/
	bool AdjustAnnotationStartEnd(ObjectIdentifier identifier, int64 start, int64 end, OCMProjectData& projectData, int64& oldStart, int64& oldEnd)
	{
		// Check if actor exists for the project.
		if (identifier.actorID > 0 && projectData.actorData.find(identifier.actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Search for the annotation.
		auto& annotations = identifier.actorID > 0 ?
			projectData.actorData[identifier.actorID].annotations :
			projectData.annotations;

		// Check if we can find an annotation with the same id for the actor.
		auto it = std::find_if(annotations.begin(), annotations.end(), [&](const Annotation& v) { return v.id == identifier.id; });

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
			for (auto& annotation : kv.second.annotations)
			{
				if (annotation.label == oldLabel)
				{
					annotation.label = newLabel;
				}
			}
		}

		// Update the label for each of the annotations for the project.
		for (auto& annotation : projectData.annotations)
		{
			if (annotation.label == oldLabel)
			{
				annotation.label = newLabel;
			}
		}

		return true;
	}

	/*
	* Changes the color of a label.
	* @param[in] label				Label for which to change the color.
	* @param[in] newColor			New color for the label.
	* @param[out] oldColor			The old color for the label.
	* @returns						Always returns true.
	*/
	bool SetProjectLabelColor(string label, uint32 newColor, OCMProjectData& projectData, uint32& oldColor)
	{
		StringUtils::StripZeroTermination(label);

		// Search for the project label in the project data.
		if (projectData.labelColors.find(label) == projectData.labelColors.end())
		{
			oldColor = newColor;
		}
		else
		{
			// Store the color.
			oldColor = projectData.labelColors[label];

			// Color did not change.
			if (oldColor == newColor) return false;
		}
		projectData.labelColors[label] = newColor;

		return true;
	}
	/*
	* Remove the color for a project label.
	* @param[in] label					Label for which the color is removed.
	* @param[in] projectData			Project data that is modified.
	* @param[out] color					The color that was removed.
	* returns							True if the color was removed.
	*									False if no color existed for the label.
	*/
	bool RemoveProjectLabelColor(string label, OCMProjectData& projectData, uint32& color)
	{
		if (projectData.labelColors.find(label) == projectData.labelColors.end())
		{
			return false;
		}

		color = projectData.labelColors[label];
		projectData.labelColors.erase(label);
		return true;
	}
	/*
	* Add a color for a project label.
	*/
	bool AddProjectLabelColor(string label, uint32 color, OCMProjectData& projectData)
	{
		projectData.labelColors[label] = color;
		return true;
	}

	// Helper functions for removing a label from annotations.

	std::vector<ObjectIdentifier> RemoveLabelFromAnnotations(string label, OCMProjectData& projectData)
	{
		std::vector<ObjectIdentifier> identifiers;

		// Update the labels for each of the annotations for each of the actors in the project.
		for (auto& kv : projectData.actorData)
		{
			for (auto& annotation : kv.second.annotations)
			{
				if (annotation.label == label)
				{
					annotation.label = projectData.labels[0];

					identifiers.push_back({ annotation.id, kv.first });
				}
			}
		}

		// Update the labels for the project.
		for (auto& annotation : projectData.annotations)
		{
			if (annotation.label == label)
			{
				annotation.label = projectData.labels[0];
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


	// Helper functions for changing project and actor names.

	/*
	* Replaces the current project name with the new project name.
	* @param[in] newProjectName				New name.
	* @param[out] oldProjectName			Retrieves the old project name.
	* @returns								True when names are changed. False if name is the same.
	*/
	bool ChangeProjectName(string newProjectName, string& oldProjectName, OCMProjectData& projectData)
	{

		if (newProjectName == projectData.projectName) return false;

		oldProjectName = projectData.projectName;
		projectData.projectName = newProjectName;

		return true;
	}

	/*
	* Changes the name of the actor to the new name.
	* @param[in] actorID
	* @param[in] newActorName					New name for the actor.
	* @param[out] oldActorName					Actor name before change.
	* @param[in] projectData
	* @returns									True when name is changed. False if actor does not exist or name is the same.
	*/
	bool ChangeActorName(uint32 actorID, string newActorName, string& oldActorName, OCMProjectData& projectData)
	{
		if (projectData.actorData.find(actorID) == projectData.actorData.end()) return false;

		if (projectData.actorData[actorID].label == newActorName) return false;

		oldActorName = projectData.actorData[actorID].label;
		projectData.actorData[actorID].label = newActorName;

		return true;
	}



	// Helper functions for removing an actor to/from the project.

	bool RemoveActor(uint32 actorID, OCMActorData& actorData, ACTOR_REMOVE_CALLBACK onActorRemove, OCMProjectData& projectData)
	{
		auto it = projectData.actorData.find(actorID);

		// Check if actor actually exists.
		if (it == projectData.actorData.end()) return false;

		// Call on the remove callback function.
		if (!onActorRemove(actorID, it->second.mediaPlayerID)) return false;


		// Return the actor data. 
		actorData.actorID = it->second.actorID;
		actorData.label = it->second.label;
		actorData.mediaPath = it->second.mediaPath;
		actorData.mediaPlayerID = it->second.mediaPlayerID;
		actorData.playbackOffset = it->second.playbackOffset;
		actorData.muted = it->second.muted;
		actorData.volume = it->second.volume;

		actorData.annotations.resize(it->second.annotations.size());
		std::copy(it->second.annotations.begin(), it->second.annotations.end(), actorData.annotations.begin());

		// Remove the actor from the project. 
		projectData.actorData.erase(it);

		return true;
	}


	// Helper functions for GetVolume media controls.

	bool VolumeChange(uint32 actorID, float32 newVolume, float32& oldVolume, OCMProjectData& projectData)
	{

		if (actorID == 0)
		{
			// Check if the GetVolume actually is being changed.
			if (newVolume == projectData.volume)
				return false;

			oldVolume = projectData.volume;
			projectData.volume = newVolume;
		}
		else
		{
			auto it = projectData.actorData.find(actorID);
			if (it == projectData.actorData.end())
			{
				return false;
			}

			// Check if the GetVolume actually is being changed.
			if (newVolume == it->second.volume)
				return false;

			oldVolume = it->second.volume;
			it->second.volume = newVolume;
		}

		return true;

	}

	bool AdjustPlaybackOffset(uint32 actorID, int64 playbackOffset, int64& prevPlaybackOffset, OCMProjectData& projectData)
	{
		auto it = projectData.actorData.find(actorID);

		// Check if actor actually exists.
		if (it == projectData.actorData.end()) return false;

		prevPlaybackOffset = it->second.playbackOffset;
		it->second.playbackOffset = playbackOffset;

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


	AddAnnotationCommand::AddAnnotationCommand(uint32 actorID, Annotation annotation)
		: actorID(actorID), annotation(annotation)
	{
	}

	bool AddAnnotationCommand::Apply(OCMProjectData& projectData)
	{
		return InsertAnnotation(actorID, annotation, projectData);
	}

	bool AddAnnotationCommand::Revert(OCMProjectData& projectData)
	{
		Annotation _annotation;
		return DeleteAnnotation({ annotation.id, actorID }, projectData, _annotation);
	}


	DeleteAnnotationCommand::DeleteAnnotationCommand(ObjectIdentifier identifier)
		: identifier(identifier)
	{
	}

	bool DeleteAnnotationCommand::Apply(OCMProjectData& projectData)
	{
		return DeleteAnnotation(identifier, projectData, annotation);
	}

	bool DeleteAnnotationCommand::Revert(OCMProjectData& projectData)
	{
		return InsertAnnotation(identifier.actorID, annotation, projectData);
	}


	SetAnnotationLabelCommand::SetAnnotationLabelCommand(ObjectIdentifier identifier, string label)
		: identifier(identifier), label(label)
	{
	}

	bool SetAnnotationLabelCommand::Apply(OCMProjectData& projectData)
	{
		return SetAnnotationLabel(identifier, label, projectData, oldLabel);
	}

	bool SetAnnotationLabelCommand::Revert(OCMProjectData& projectData)
	{
		return SetAnnotationLabel(identifier, oldLabel, projectData, label);
	}


	SetAnnotationDescriptionCommand::SetAnnotationDescriptionCommand(ObjectIdentifier identifier, string description)
		: identifier(identifier), description(description)
	{
	}

	bool SetAnnotationDescriptionCommand::Apply(OCMProjectData& projectData)
	{
		return SetAnnotationDescription(identifier, description, projectData, oldDescription);
	}

	bool SetAnnotationDescriptionCommand::Revert(OCMProjectData& projectData)
	{
		return SetAnnotationDescription(identifier, oldDescription, projectData, description);
	}


	SetAnnotationStartEndCommand::SetAnnotationStartEndCommand(ObjectIdentifier identifier, int64 start, int64 end)
		: identifier(identifier), start(start), end(end)
	{
	}

	bool SetAnnotationStartEndCommand::Apply(OCMProjectData& projectData)
	{
		return AdjustAnnotationStartEnd(identifier, start, end, projectData, oldStart, oldEnd);
	}

	bool SetAnnotationStartEndCommand::Revert(OCMProjectData& projectData)
	{
		return AdjustAnnotationStartEnd(identifier, oldStart, oldEnd, projectData, start, end);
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
		removedLabels = RemoveLabelFromAnnotations(label, projectData);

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
		for (ObjectIdentifier& identifier : removedLabels)
		{
			SetAnnotationLabel(identifier, label, projectData, dummy);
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




	ChangeProjectNameCommand::ChangeProjectNameCommand(string newProjectName)
		: newProjectName(newProjectName)
	{
	}

	bool ChangeProjectNameCommand::Apply(OCMProjectData& projectData)
	{
		return ChangeProjectName(newProjectName, oldProjectName, projectData);
	}

	bool ChangeProjectNameCommand::Revert(OCMProjectData& projectData)
	{
		return ChangeProjectName(oldProjectName, newProjectName, projectData);
	}


	ChangeActorNameCommand::ChangeActorNameCommand(uint32 actorID, string newActorName)
		: actorID(actorID), newActorName(newActorName)
	{
	}

	bool ChangeActorNameCommand::Apply(OCMProjectData& projectData)
	{
		return ChangeActorName(actorID, newActorName, oldActorName, projectData);
	}

	bool ChangeActorNameCommand::Revert(OCMProjectData& projectData)
	{
		return ChangeActorName(actorID, oldActorName, newActorName, projectData);
	}



	AddActorCommand::AddActorCommand(uint32 actorID, ActorCreateData createData, ACTOR_ADD_CALLBACK onActorAdd, ACTOR_REMOVE_CALLBACK onActorRemove)
		: actorID(actorID), createData(createData), onActorAdd(onActorAdd), onActorRemove(onActorRemove)
	{
	}

	bool AddActorCommand::Apply(OCMProjectData& projectData)
	{

		// Construct actor data.
		OCMActorData actorData{};
		actorData.actorID = actorID;
		actorData.label = createData.label;
		actorData.mediaPath = createData.mediaPath;
		actorData.muted = createData.muted;
		actorData.volume = createData.volume;

		// Set the media player id. The user may query this in the 
		// callback function and set up the media player accordingly.
		actorData.mediaPlayerID = createData.mediaPlayerID;

		// Set defaults.
		actorData.annotations = {};
		actorData.playbackOffset = 0;

		// Add to project.
		projectData.actorData[actorID] = actorData;

		// Whenever the callback fails, we remove the actor from the project again and return faillure.
		if (!onActorAdd(actorID, createData.mediaPath, projectData.actorData[actorID].mediaPlayerID))
		{
			auto it = projectData.actorData.find(actorID);
			if (it != projectData.actorData.end()) projectData.actorData.erase(it);

			return false;
		}

		return true;
	}

	bool AddActorCommand::Revert(OCMProjectData& projectData)
	{
		// We do not need to store the actor data as reverting the addition of a 
		// new actor, always yields an "empty" OCMActorData" container.
		OCMActorData dummy{};
		return RemoveActor(actorID, dummy, onActorRemove, projectData);
	}


	RemoveActorCommand::RemoveActorCommand(uint32 actorID, ACTOR_ADD_CALLBACK onActorAdd, ACTOR_REMOVE_CALLBACK onActorRemove)
		: actorID(actorID), onActorAdd(onActorAdd), onActorRemove(onActorRemove), actor({})
	{
	}

	bool RemoveActorCommand::Apply(OCMProjectData& projectData)
	{
		return RemoveActor(actorID, actor, onActorRemove, projectData);
	}

	bool RemoveActorCommand::Revert(OCMProjectData& projectData)
	{
		// Add the actor to the project.
		projectData.actorData[actorID] = actor;

		if (!onActorAdd(actorID, actor.mediaPath, projectData.actorData[actorID].mediaPlayerID))
		{
			auto it = projectData.actorData.find(actorID);
			if (it != projectData.actorData.end()) projectData.actorData.erase(it);

			return false;
		}

		return true;
	}


	VolumeChangeCommand::VolumeChangeCommand(uint32 actorID, float32 newVolume)
		: actorID(actorID), newVolume(newVolume), oldVolume(0.0f)
	{
	}

	bool VolumeChangeCommand::Apply(OCMProjectData& projectData)
	{
		return VolumeChange(actorID, newVolume, oldVolume, projectData);
	}

	bool VolumeChangeCommand::Revert(OCMProjectData& projectData)
	{
		return VolumeChange(actorID, oldVolume, newVolume, projectData);
	}


	ToggleMuteCommand::ToggleMuteCommand(uint32 actorID)
		: actorID(actorID)
	{
	}

	bool ToggleMuteCommand::Apply(OCMProjectData& projectData)
	{
		// Cannot toggle mute for the project, since the project does not maintain
		// a global GetMuted state. 
		if (actorID == 0) return false;

		// Find the actor. 
		if (projectData.actorData.find(actorID) == projectData.actorData.end())
		{
			return false;
		}

		// Toggle the mute command.
		projectData.actorData[actorID].muted = !projectData.actorData[actorID].muted;

		return true;
	}

	bool ToggleMuteCommand::Revert(OCMProjectData& projectData)
	{
		// We apply a toggle on a binary value.
		return Apply(projectData);
	}


	AdjustPlaybackOffsetCommand::AdjustPlaybackOffsetCommand(uint32 actorID, int64 playbackOffset)
		: actorID(actorID), playbackOffset(playbackOffset), prevPlaybackOffset(0)
	{
	}

	bool AdjustPlaybackOffsetCommand::Apply(OCMProjectData& projectData)
	{
		return AdjustPlaybackOffset(actorID, playbackOffset, prevPlaybackOffset, projectData);
	}

	bool AdjustPlaybackOffsetCommand::Revert(OCMProjectData& projectData)
	{
		return AdjustPlaybackOffset(actorID, prevPlaybackOffset, playbackOffset, projectData);
	}


	SetLabelColorCommand::SetLabelColorCommand(string label, uint32 newColor)
		: label(label), newColor(newColor)
	{
	}

	bool SetLabelColorCommand::Apply(OCMProjectData& projectData)
	{
		return SetProjectLabelColor(label, newColor, projectData, oldColor);
	}

	bool SetLabelColorCommand::Revert(OCMProjectData& projectData)
	{
		return SetProjectLabelColor(label, oldColor, projectData, newColor);
	}


	AddLabelColorCommand::AddLabelColorCommand(string label, uint32 color)
		: label(label), color(color)
	{
	}

	bool AddLabelColorCommand::Apply(OCMProjectData& projectData)
	{
		return AddProjectLabelColor(label, color, projectData);
	}

	bool AddLabelColorCommand::Revert(OCMProjectData& projectData)
	{
		return RemoveProjectLabelColor(label, projectData, color);
	}


	RemoveLabelColorCommand::RemoveLabelColorCommand(string label)
		: label(label)
	{
	}

	bool RemoveLabelColorCommand::Apply(OCMProjectData& projectData)
	{
		return RemoveProjectLabelColor(label, projectData, color);
	}

	bool RemoveLabelColorCommand::Revert(OCMProjectData& projectData)
	{
		return AddProjectLabelColor(label, color, projectData);
	}

}; // End of namespace app.