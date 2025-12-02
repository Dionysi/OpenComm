#include "OCMProject.h"
#include "app/utilities/StringUtils.h"
#include "app/utilities/FileDialogUtils.h"
#include "core/error/Assert.h"
#include "core/error/FatalError.h"
#include "core/debug/Log.h"
#include "version.h"
#include <fstream>
#include <ImGui/imgui.h>

#include "OpenComm.h"
#include "app/gui/GuiStyle.h"

#include <nlohmann/json.hpp>
using json = nlohmann::json;

namespace app
{

	OCMProject::OCMProject(OCMProjectData data)
		: m_ProjectData(data)
	{
		// Retrieve largest actor id and annotation id.
		m_NextActorID = 1;
		m_NextItemID = 1;

		for (auto& actor : MapRange<uint32, OCMActorData>{ &m_ProjectData.actorData })
		{
			if (actor.actorID >= m_NextActorID)
			{
				m_NextActorID = actor.actorID + 1;
			}

			for (auto& annotation : actor.annotations)
			{
				if (annotation.id >= m_NextItemID)
				{
					m_NextItemID = annotation.id + 1;
				}
			}
		}

		// Also include the project's annotations when considering item id's.
		for (auto& annotation : data.annotations)
		{
			if (annotation.id >= m_NextItemID)
			{
				m_NextItemID = annotation.id + 1;
			}
		}

	}


	bool OCMProject::ApplyCommand(std::unique_ptr<Command> command)
	{
		// Try apply command.
		if (!command->Apply(m_ProjectData))
		{
			// Command failed, do not update the stack.
			return false;
		}

		// Debug saveguard to enforce that the cursor does not point
		// outside of the command stack.
		ASSERT_DEBUG(m_CommandCursor <= m_CommandStack.size());

		// Command cursor does not point to the back of the stack.
		// Purge the tail of the stack.
		if (m_CommandCursor < m_CommandStack.size())
		{
			m_CommandStack.erase(m_CommandStack.begin() + m_CommandCursor, m_CommandStack.end());
		}

		// Add the command cursor the back of the stack. 
		m_CommandStack.push_back(std::move(command));
		m_CommandCursor++;

		return true;
	}


	bool OCMProject::RevertSingleCommand()
	{
		// Revert the command. On faillure we do not decrement the command cursor.
		if (!m_CommandStack[m_CommandCursor - 1]->Revert(m_ProjectData))
		{
			return false;
		}

		m_CommandCursor--;

		// We reset beyond the previous save state. Indicate that we require a full save.
		if (m_CommandCursor < m_SavedCommandCursor)
		{
			m_SavedCommandCursor = UINT64_MAX;
		}

		return true;
	}

	bool OCMProject::RedoSingleCommand()
	{
		// Try redoing the command at the command cursor. On failure, 
		// command cursor does not get updated.
		if (!m_CommandStack[m_CommandCursor]->Apply(m_ProjectData))
		{
			// Command failed.
			return false;
		}

		// Update the command cursor.
		m_CommandCursor++;

		return true;
	}


	bool OCMProject::RevertCommandChain()
	{
		while (m_CommandCursor > 0)
		{
			// Check if at the start of the command chain.
			CommandChainStart* ccs = dynamic_cast<CommandChainStart*>(m_CommandStack[m_CommandCursor - 1].get());

			if (ccs)
			{
				// Start of chain found. Revert CommandChainStart and return.
				RevertSingleCommand();
				return true;
			}

			// Check if we found a commmand chain within the command chain. 
			CommandChainEnd* cce = dynamic_cast<CommandChainEnd*>(m_CommandStack[m_CommandCursor - 1].get());

			// Command chain found within command chain. Revert chain.
			if (cce)
			{
				// Revert the CommandChainEnd.
				RevertSingleCommand();
				// Revert remainder of chain.
				if (!RevertCommandChain())
				{
					core::Debug::Log("Failed to revert command chain within command chain.");
					return false;
				}
			}
			// Revert the next command.
			else
			{
				if (!RevertSingleCommand())
				{
					core::Debug::Log("Failed to revert command in command chain.");
					return false;
				}
			}

		}

		// Exhausted command stack.
		return false;
	}

	bool OCMProject::RedoCommandChain()
	{
		while (m_CommandCursor < m_CommandStack.size())
		{
			// Check if at the end of the command chain.
			CommandChainEnd* cce = dynamic_cast<CommandChainEnd*>(m_CommandStack[m_CommandCursor].get());

			if (cce)
			{
				// End of chain found. Revert CommandChainEnd and return.
				RedoSingleCommand();
				return true;
			}

			// Check if we found a commmand chain within the command chain. 			
			CommandChainStart* ccs = dynamic_cast<CommandChainStart*>(m_CommandStack[m_CommandCursor].get());

			if (ccs)
			{
				// Redo the CommandChainStart command.
				RedoSingleCommand();
				// Redo the remainder of the stack.
				if (!RedoCommandChain())
				{
					core::Debug::Log("Failed to redo command chain within command chain.");
					return false;
				}
			}
			// Redo the next command.
			else
			{
				if (!RedoSingleCommand())
				{
					core::Debug::Log("Failed to redo command in command chain.");
					return false;
				}
			}
		}

		// Exhausted command stack.
		return false;
	}


	bool OCMProject::MergeAnnotations(uint32 actorID, std::vector<ObjectIdentifier> identifiers, uint32& annotationID)
	{
		// Nothing to merge when there is less than two annotations.
		if (identifiers.size() < 2) return false;

		std::vector<Annotation> annotations;

		// Fetch annotations corresponding to the given identifiers.
		for (const auto& identifier : identifiers)
		{
			// Fail on actorIDs not matching.
			if (identifier.actorID != actorID) return false;

			// Search for the annotation.
			const Annotation* annotation = FindAnnotation(identifier);

			// Annotation does not exist.
			if (!annotation) return false;

			annotations.emplace_back(Annotation{
				annotation->id,
				annotation->start,
				annotation->end,
				annotation->label,
				annotation->description
				});
		}

		// Sort annotations based on the start.
		std::sort(annotations.begin(), annotations.end(),
			[](const Annotation& a, const Annotation& b) { return a.start < b.start; });

		// Merge annotations into one. Start with first.
		Annotation merged = annotations[0];
		annotations.erase(annotations.begin(), annotations.begin() + 1); // Remove first to avoid duplication of description.

		// Get label, description, and end.
		for (const Annotation& a : annotations)
		{
			// Append annotation's description when not empty.
			if (!a.description.empty())
			{
				merged.description += string(" ") + a.description;
			}
			// Set annotation's label if current is default label.
			if (merged.label == m_ProjectData.labels[0])
			{
				merged.label = a.label;
			}
			// Set end of annotation if the latest.
			merged.end = std::max(merged.end, a.end);
		}


		// Delete current annotations and add new one.
		uint64 cmndCursor = GetCommandCursor();
		StartCommandChain();

		Annotation dummy;
		for (const ObjectIdentifier id : identifiers)
		{
			if (DeleteAnnotation(id, dummy)) continue;

			// Failed to delete, undo changes and return.
			ClearStateToCursor(cmndCursor);
			return false;
		}

		// Add new annotation.
		if (!AddAnnotation(actorID, merged, annotationID))
		{
			// Failed to add merged annotation. Undo changes and return.
			ClearStateToCursor(cmndCursor);
			return false;
		}

		// End command chain.
		EndCommandChain();

		return true;
	}

	bool OCMProject::IsItemSelected(ObjectIdentifier identifier)
	{
		auto it = std::find_if
		(
			m_ProjectData.selectedItems.begin(),
			m_ProjectData.selectedItems.end(),
			[&](const ObjectIdentifier& a)
			{
				return a.id == identifier.id && a.actorID == identifier.actorID;
			}
		);

		return it != m_ProjectData.selectedItems.end();
	}


	bool OCMProject::LabelExists(string label)
	{

		StringUtils::StripZeroTermination(label);

		return std::find(m_ProjectData.labels.begin(), m_ProjectData.labels.end(), label) != m_ProjectData.labels.end();
	}

	string OCMProject::SerializeProject()
	{
		// Add project version to the save-file.
		string version =
			std::to_string(OCM_VERSION_MAJOR) + string(".") +
			std::to_string(OCM_VERSION_MINOR) + string(".") +
			std::to_string(OCM_VERSION_PATCH);

		// Convert to json.
		json j = m_ProjectData;

		j["version"] = version;

		// Convert to string.
		return j.dump(4);
	}

	bool OCMProject::FindNextAnnotation(int64 s, int64 offset, const std::vector<Annotation>& others, uint32& idOut) const
	{
		// Go over annotations in order (because sorted).
		for (const Annotation& a : others)
		{
			if ((a.start - offset) <= s) continue;

			idOut = a.id;
			return true;
		}
		// No annotation found.
		return false;
	}

	bool OCMProject::FindPreviousAnnotation(int64 s, int64 offset, const std::vector<Annotation>& others, uint32& idOut) const
	{
		// Go over annotations in reverse order (because sorted).
		for (auto it = others.rbegin(); it < others.rend(); it++)
		{
			if ((it->start - offset) >= s) continue;

			idOut = it->id;
			return true;
		}

		// No annotation found.
		return false;
	}


	std::unique_ptr<OCMProject> OCMProject::CreateEmpty(string projectName)
	{

		// Setup the empty project state.
		OCMProjectData data{};
		data.projectName = projectName;
		data.labels.push_back("None");
		data.labelColors[data.labels.back()] = ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.75f);
		data.volume = 1.0f;

		return std::unique_ptr<OCMProject>(new OCMProject(data));
	}

	std::unique_ptr<OCMProject> OCMProject::Load(string path)
	{
		// Open file at location.
		std::ifstream ifs(path);

		if (!ifs)
		{
			return nullptr;
		}

		// Load json.
		json j = json::parse(ifs);

		// TODO: add version check for compatibility in future releases.
		string version = string(j.at("version"));
		std::vector<string> versionSplits = StringUtils::SplitString(version, string("."));

		// For now only allow same or older versions.
		bool versionEquals = VERSION_OLDER_EQUAL(std::stoi(versionSplits[0]), std::stoi(versionSplits[1]), std::stoi(versionSplits[2]));
		if (!versionEquals) return nullptr;

		// Remove the version from the json.
		j.erase("version");

		// Try convert to project OCMProjectData.
		try
		{
			OCMProjectData data = j.template get<OCMProjectData>();

			// Add colors for each of the labels if they do not exist.
			uint32 color = ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.75f);

			for (const string& label : data.labels)
			{
				if (data.labelColors.find(label) == data.labelColors.end())
				{
					data.labelColors[label] = color;
				}
			}

			std::unique_ptr<OCMProject> project = std::unique_ptr<OCMProject>(new OCMProject(data));
			project->m_SaveFile = path;
			return std::move(project);
		}
		catch (const json::exception& e)
		{
			core::Debug::Log(e.what());
			return nullptr;
		}
	}

	OCMProject::~OCMProject()
	{
		// TODO: if the user has any unsaved data, back-up 
		// automatically in separate save-file.
	}


	/* Project manipulation functions. */


	bool OCMProject::AddAnnotation(uint32 actorID, Annotation annotation, uint32& annotationID)
	{
		annotation.id = m_NextItemID;

		// Make sure that start and end are set properly.
		if (annotation.start > annotation.end) std::swap(annotation.start, annotation.end);

		// If the label is empty, we set the default label.
		if (annotation.label.empty() && m_ProjectData.labels.size() > 0)
		{
			annotation.label = m_ProjectData.labels[0];
		}

		// Check if the item contains a label that does not exist in the project.
		bool addLabel = !LabelExists(annotation.label) && !annotation.label.empty();

		// Start mock commands.
		uint64 cmndCursor = GetCommandCursor();

		if (addLabel)
		{
			// Start a command chain for adding the label as well as adding the annotation.
			StartCommandChain();

			// Try to add the label.
			if (!AddLabel(annotation.label))
			{
				// On faillure, undo any of the mock commands and return false.
				ClearStateToCursor(cmndCursor);
				return false;
			}
		}

		// Create command and apply.
		if (!ApplyCommand(std::make_unique<AddAnnotationCommand>(actorID, annotation)))
		{
			// Clear the mock commands.
			if (addLabel) ClearStateToCursor(cmndCursor);

			return false;
		}

		// Finish the command chain and commit the mock commands.
		if (addLabel)
		{
			EndCommandChain();
		}

		// On success retrieve the id and increment the counter.
		annotationID = m_NextItemID++;

		return true;
	}

	bool OCMProject::DeleteAnnotation(ObjectIdentifier identifier, Annotation& annotation)
	{
		// Check if item is selected.
		bool itemSelected = IsItemSelected(identifier);

		// Start tracking mock commands because we perform multiple commands at once.
		uint64 cmndCursor = GetCommandCursor();
		if (itemSelected)
		{
			// Start command chain to chain select/deselect + delete together.
			StartCommandChain();

			// Deselect the item.
			ToggleSelectItem(identifier);
		}

		// Apply the delete command.
		if (!ApplyCommand(std::make_unique<DeleteAnnotationCommand>(identifier)))
		{
			// On faillure clear the mock command.
			if (itemSelected) ClearStateToCursor(cmndCursor);

			return false;
		}

		if (itemSelected)
		{
			EndCommandChain();
		}

		// On success retrieve the annotation.
		DeleteAnnotationCommand* command = dynamic_cast<DeleteAnnotationCommand*>(
			itemSelected ? m_CommandStack[m_CommandStack.size() - 2].get() :
			m_CommandStack[m_CommandStack.size() - 1].get());

		annotation = command->annotation;
		return true;

	}

	bool OCMProject::DeleteSelectedAnnotations()
	{
		// No currently selected items.
		if (m_ProjectData.selectedItems.size() == 0) return false;

		// Start mock-commands in case anything goes wrong along the way.
		// In this case we can simply undo everything and return faillure.
		uint64 cmndCursor = GetCommandCursor();

		// Start command chain for undo/redo deletion of multiple items.
		StartCommandChain();

		// Copy identifiers.
		std::vector<ObjectIdentifier> selected;
		selected.resize(m_ProjectData.selectedItems.size());
		std::copy(m_ProjectData.selectedItems.begin(), m_ProjectData.selectedItems.end(), selected.begin());

		// Delete each of the selected items.
		Annotation dummy;
		for (const ObjectIdentifier& identifier : selected)
		{
			if (!DeleteAnnotation(identifier, dummy))
			{
				core::Debug::Log("[OCMProject::DeleteSelectedAnnotations] Could not delete annotation (%u) for actor (%u)", identifier.id, identifier.actorID);

				// Undo all changes so far.
				ClearStateToCursor(cmndCursor);
				return false;
			}
		}


		// End chain and commit changes.
		EndCommandChain();

		return true;
	}


	bool OCMProject::SetAnnotationLabel(ObjectIdentifier identifier, string label)
	{
		// Check if the item contains a label that does not exist in the project.
		bool addLabel = !LabelExists(label);

		// Start mock commands.
		uint64 cmndCursor = GetCommandCursor();
		// Label needs to be added to the project.
		if (addLabel)
		{
			// Start a command chain for adding the label as well as adding the annotation.
			StartCommandChain();

			// Try to add the label.
			if (!AddLabel(label))
			{
				// On faillure, undo any of the mock commands and return false.
				ClearStateToCursor(cmndCursor);
				return false;
			}
		}

		// Apply the command.
		if (!ApplyCommand(std::make_unique<SetAnnotationLabelCommand>(identifier, label)))
		{
			// Clear the mock stack if performing multiple actions.
			if (addLabel) ClearStateToCursor(cmndCursor);

			return false;
		}

		// Commit mock stack and end command chain.
		if (addLabel)
		{
			EndCommandChain();
		}


		return true;
	}

	bool OCMProject::SetAnnotationDescription(ObjectIdentifier identifier, string description)
	{
		return ApplyCommand(std::make_unique<SetAnnotationDescriptionCommand>(identifier, description));
	}

	bool OCMProject::AdjustAnnotationStartEnd(ObjectIdentifier identifier, int64 start, int64 end)
	{
		return ApplyCommand(std::make_unique<SetAnnotationStartEndCommand>(identifier, start, end));
	}


	bool OCMProject::SetActorLabel(uint32 actorID, string label)
	{
		return ApplyCommand(std::make_unique<SetActorLabelCommand>(actorID, label));
	}

	bool OCMProject::SetActorMediaPath(uint32 actorID, string path)
	{
		return ApplyCommand(std::make_unique<SetActorMediaPathCommand>(actorID, path));
	}

	bool OCMProject::SetActorMediaPlayerID(uint32 actorID, uint32 mediaPlayerID)
	{
		return ApplyCommand(std::make_unique<SetActorMediaPlayerIDCommand>(actorID, mediaPlayerID));
	}


	bool OCMProject::SetProjectName(string projectName)
	{
		return ApplyCommand(std::make_unique<SetProjectNameCommand>(projectName));
	}


	bool OCMProject::AddLabel(string& label)
	{
		uint32 color = ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.75f);

		// Set color from automatically generated color palette.
		std::vector<uint32> palette = ImGuiEx::GeneratePalette(OpenComm::Config().guiStyle);
		if (palette.size() > m_ProjectData.labels.size())
		{
			color = palette[m_ProjectData.labels.size()];
		}

		return AddLabel(label, color);
	}

	bool OCMProject::AddLabel(string& label, uint32 color)
	{
		if (label.empty()) return false;

		// Start tracking mock changes in case of faillure.
		uint64 cmndCursor = GetCommandCursor();
		if (!StartCommandChain())
		{
			ClearStateToCursor(cmndCursor);
			return false;
		}

		// Add the new label.
		if (!ApplyCommand(std::make_unique<AddLabelCommand>(label)))
		{
			ClearStateToCursor(cmndCursor);
			return false;
		}

		// Retrieve the final label name.
		label = dynamic_cast<AddLabelCommand*>(m_CommandStack.back().get())->label;

		// Add a color for the label.
		if (!ApplyCommand(std::make_unique<AddLabelColorCommand>(label, color)))
		{
			ClearStateToCursor(cmndCursor);
			return false;
		}

		// End the command chain.
		if (!EndCommandChain())
		{
			ClearStateToCursor(cmndCursor);
			return false;
		}

		return true;
	}


	bool OCMProject::RemoveLabel(string label)
	{
		if (m_ProjectData.labels.size() > 0)
		{
			// Default label.
			if (m_ProjectData.labels[0] == label)
			{
				return false;
			}
		}

		if (label.empty()) return false;

		// Track mock changes.
		uint64 cmndCursor = GetCommandCursor();

		// Start chain.
		if (!StartCommandChain())
		{
			ClearStateToCursor(cmndCursor);
			return false;
		}

		// Remove the label.
		if (!ApplyCommand(std::make_unique<RemoveLabelCommand>(label)))
		{
			ClearStateToCursor(cmndCursor);
			return false;
		}

		// Remove the color for the label.
		if (!ApplyCommand(std::make_unique<RemoveLabelColorCommand>(label)))
		{
			ClearStateToCursor(cmndCursor);
			return false;
		}

		// End chain.
		if (!EndCommandChain())
		{
			ClearStateToCursor(cmndCursor);
			return false;
		}

		return true;
	}

	bool OCMProject::RenameLabel(string oldLabel, string& newLabel)
	{
		if (oldLabel.empty() || newLabel.empty()) return false;

		if (m_ProjectData.labels.size() > 0)
		{
			if (m_ProjectData.labels[0] == oldLabel)
			{
				return false;
			}
		}

		// Start tracking mock changes.
		uint64 cmndCursor = GetCommandCursor();

		if (!StartCommandChain())
		{
			ClearStateToCursor(cmndCursor);
			return false;
		}

		if (!ApplyCommand(std::make_unique<RenameLabelCommand>(oldLabel, newLabel)))
		{
			ClearStateToCursor(cmndCursor);
			return false;
		}

		// Retrieve the final label name.
		newLabel = dynamic_cast<RenameLabelCommand*>(m_CommandStack.back().get())->newLabel;


		// Retrieve label color.
		if (m_ProjectData.labelColors.find(oldLabel) != m_ProjectData.labelColors.end())
		{
			uint32 color = m_ProjectData.labelColors[oldLabel];

			// Remove color for old label.
			if (!ApplyCommand(std::make_unique<RemoveLabelColorCommand>(oldLabel)))
			{
				ClearStateToCursor(cmndCursor);
				return false;
			}
			// Add color for new label.
			if (!ApplyCommand(std::make_unique<AddLabelColorCommand>(newLabel, color)))
			{
				ClearStateToCursor(cmndCursor);
				return false;
			}
		}
		else
		{
			uint32 color = ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.75f);

			// Add color for new label.
			if (!ApplyCommand(std::make_unique<AddLabelColorCommand>(newLabel, color)))
			{
				ClearStateToCursor(cmndCursor);
				return false;
			}
		}

		// End command chain.
		if (!EndCommandChain())
		{
			ClearStateToCursor(cmndCursor);
			return false;
		}

		return true;
	}

	bool OCMProject::ChangeLabelColor(string label, uint32 newColor)
	{
		if (label.empty()) return false;

		return ApplyCommand(std::make_unique<SetLabelColorCommand>(label, newColor));
	}


	bool OCMProject::MoveLabel(int32 a, int32 b)
	{
		// Check if out of bounds.
		if (a <= 0 || a > m_ProjectData.labels.size()) return false;
		if (b <= 0 || b > m_ProjectData.labels.size()) return false;
		if (a == b) return false;

		if (!ApplyCommand(std::make_unique<MoveLabelPositionCommand>(a, b)))
		{
			return false;
		}

		return true;
	}


	bool OCMProject::ToggleSelectItem(ObjectIdentifier identifier)
	{
		// Item currently selected: deselect item.
		if (IsItemSelected(identifier))
		{
			if (ApplyCommand(std::make_unique<DeselectItemCommand>(identifier)))
			{
				return false;
			}
			return true;
		}
		// Item not selected: select item.
		else
		{
			if (ApplyCommand(std::make_unique<SelectItemCommand>(identifier)))
			{
				return true;
			}
			return false;
		}
	}

	void OCMProject::DeselectAllItems()
	{
		// Check if any items to deselect.
		if (m_ProjectData.selectedItems.size() == 0) return;


		// Copy identifiers.
		std::vector<ObjectIdentifier> selected;
		selected.resize(m_ProjectData.selectedItems.size());
		std::copy(m_ProjectData.selectedItems.begin(), m_ProjectData.selectedItems.end(), selected.begin());


		// Deselect all items.
		StartCommandChain();

		for (const ObjectIdentifier& identifier : selected)
		{
			ToggleSelectItem(identifier);
		}

		EndCommandChain();

	}

	bool OCMProject::ChangeProjectName(string name)
	{
		return ApplyCommand(std::make_unique<ChangeProjectNameCommand>(name));
	}

	bool OCMProject::ChangeActorName(uint32 actorID, string name)
	{
		return ApplyCommand(std::make_unique<ChangeActorNameCommand>(actorID, name));
	}



	bool OCMProject::AddActor(ActorCreateData createData, ACTOR_ADD_CALLBACK onActorAdd, ACTOR_REMOVE_CALLBACK onActorRemove)
	{
		if (!ApplyCommand(std::make_unique<AddActorCommand>(m_NextActorID, createData, onActorAdd, onActorRemove))) return false;

		// Commit to the actor id.
		m_NextActorID++;

		return true;
	}

	bool OCMProject::RemoveActor(uint32 actorID, ACTOR_ADD_CALLBACK onActorAdd, ACTOR_REMOVE_CALLBACK onActorRemove)
	{
		return ApplyCommand(std::make_unique<RemoveActorCommand>(actorID, onActorAdd, onActorRemove));
	}


	bool OCMProject::ChangeVolume(uint32 actorID, float32 volume)
	{
		return ApplyCommand(std::make_unique<VolumeChangeCommand>(actorID, volume));
	}

	bool OCMProject::ToggleMute(uint32 actorID)
	{
		return ApplyCommand(std::make_unique<ToggleMuteCommand>(actorID));
	}

	bool OCMProject::AdjustPlaybackOffset(uint32 actorID, int64 playbackOffset)
	{
		return ApplyCommand(std::make_unique<AdjustPlaybackOffsetCommand>(actorID, playbackOffset));
	}



	bool OCMProject::StartCommandChain()
	{
		return ApplyCommand(std::make_unique<CommandChainStart>());
	}

	bool OCMProject::EndCommandChain()
	{
		return ApplyCommand(std::make_unique<CommandChainEnd>());
	}


	bool OCMProject::RevertCommand()
	{
		// No more commands to revert.
		if (m_CommandCursor == 0)
		{
			return false;
		}

		// Debug saveguard to enforce that the cursor does not point
		// outside of the command stack.
		ASSERT_RELEASE(m_CommandCursor <= m_CommandStack.size());

		// Check to see if we require to revert the end of a command stack.
		CommandChainEnd* cce = dynamic_cast<CommandChainEnd*>(m_CommandStack[m_CommandCursor - 1].get());

		// Revert command chain.
		if (cce)
		{
			// Revert the CommandChainEnd command.
			RevertSingleCommand();

			// Revert the remainder of the command chain.
			return RevertCommandChain();
		}
		// Revert single command.
		else return RevertSingleCommand();
	}

	bool OCMProject::RedoCommand()
	{
		// Action cursor points to the top of the command stack.
		if (m_CommandCursor == m_CommandStack.size())
		{
			return false;
		}

		// Debug saveguard to enforce that the cursor does not point
		// outside of the command stack.
		ASSERT_RELEASE(m_CommandCursor <= m_CommandStack.size());

		// Check to see if we require to revert the end of a command stack.
		CommandChainStart* ccs = dynamic_cast<CommandChainStart*>(m_CommandStack[m_CommandCursor].get());

		// Redo the actions in the command chain.
		if (ccs)
		{
			// Redo the CommandChainStart command.
			RedoSingleCommand();

			// Redo the remainder of the comand chain.
			return RedoCommandChain();
		}
		// Redo single command.
		else return RedoSingleCommand();
	}


	uint64 OCMProject::GetCommandCursor()
	{
		//// Already tracking mock changes, only one "save" at a time.
		//if (m_TrackMockChanges) return;

		//m_TrackMockChanges = true;
		//m_MockCommandCursor = m_CommandCursor;

		return m_CommandCursor;
	}

	void OCMProject::ClearStateToCursor(uint64 commandCursorPos)
	{
		while (m_CommandCursor > commandCursorPos)
			//while (m_CommandCursor > m_MockCommandCursor)
		{
			if (!RevertCommand())
			{
				ERROR("Failed to revert mock command.");
			}
		}

		// Delete all commands from the stack that were cleared by the mock state.
		m_CommandStack.erase(m_CommandStack.begin() + m_CommandCursor, m_CommandStack.end());

		//m_TrackMockChanges = false;
	}

	void OCMProject::ClearHistory()
	{
		m_CommandCursor = 0;
		m_CommandStack.clear();
		m_SavedCommandCursor = UINT64_MAX;
	}


	bool OCMProject::IsDirty() const
	{
		// Select the proper command cursor.
		uint64 cmdCursor = m_TrackMockChanges ? m_MockCommandCursor : m_CommandCursor;

		// Dirty if the command cursor and the saved command cursor are not equal.
		return m_SavedCommandCursor != cmdCursor;
	}

	bool OCMProject::Save()
	{

		// Whenever the project does not have any unsaved changes,
		// simply return success.
		if (!IsDirty())
		{
			return true;
		}

		if (m_SaveFile.empty())
		{
			// Note that we created a circular dependency. However,
			// we should never end up in an endless recursive loop
			// as save-as only calls Save() whenever the user 
			// successfully selects a new save file.
			return SaveAs();
		}

		// Overwrite the data on disk.
		std::ofstream ofs(m_SaveFile, std::ios::out | std::ios::trunc);

		// Failed to open the file.
		// Reset save file path.
		if (!ofs)
		{
			m_SaveFile.clear();
			return false;
		}

		// Write to disk.
		ofs << SerializeProject();
		ofs.close();

		// Update the command cursor.
		m_SavedCommandCursor = m_CommandCursor;

		// Redo the mock changes.
		if (m_TrackMockChanges)
		{
			while (m_CommandCursor < m_CommandStack.size())
			{
				if (!RedoCommand())
				{
					ERROR("Failed to redo mock command");
				}
			}
		}

		return true;
	}

	bool OCMProject::SaveAs()
	{
		string newFilePath;
		// Select save-file from disk.
		if (!FileDialogUtils::SelectSaveFileDialog(newFilePath, m_ProjectData.projectName, "Save file", { "*.ocm" }))
		{
			return false;
		}

		// Check if selected file has correct file extension.
		if (!StringUtils::EndsWith(newFilePath, string(".ocm")))
		{
			newFilePath += string(".ocm");
		}

		// Overwrite the data on disk.
		std::ofstream ofs(newFilePath, std::ios::out | std::ios::trunc);

		// Failed to open the file.
		// Reset save file path.
		if (!ofs)
		{
			return false;
		}

		// Write to disk.
		ofs << SerializeProject();
		ofs.close();

		// Update the command cursor.
		m_SavedCommandCursor = m_CommandCursor;

		// Redo the mock changes.
		if (m_TrackMockChanges)
		{
			while (m_CommandCursor < m_CommandStack.size())
			{
				if (!RedoCommand())
				{
					ERROR("Failed to redo mock command");
				}
			}
		}

		m_SaveFile = newFilePath;

		return true;
	}


	/* Iterators and data access. */

	MapRange<uint32, OCMActorData> OCMProject::Actors()
	{
		return MapRange<uint32, OCMActorData>{ &m_ProjectData.actorData };
	}

	ConstMapRange<uint32, OCMActorData> OCMProject::Actors() const
	{
		return ConstMapRange<uint32, OCMActorData>{ &m_ProjectData.actorData };
	}

	ConstMapKeyRange<uint32, OCMActorData> OCMProject::ActorIDs() const
	{
		return ConstMapKeyRange<uint32, OCMActorData>{ &m_ProjectData.actorData };
	}


	VectorRange<string> OCMProject::Labels()
	{
		return VectorRange<string>{ &m_ProjectData.labels };
	}

	ConstVectorRange<string> OCMProject::Labels() const
	{
		return ConstVectorRange<string>{ &m_ProjectData.labels };
	}


	MapRange<string, uint32> OCMProject::LabelColors()
	{
		return MapRange<string, uint32>{ &m_ProjectData.labelColors };
	}

	ConstMapRange<string, uint32> OCMProject::LabelColors() const
	{
		return ConstMapRange<string, uint32>{ &m_ProjectData.labelColors };
	}


	VectorRange<Annotation> OCMProject::Annotations()
	{
		return VectorRange<Annotation>{ &m_ProjectData.annotations };
	}

	ConstVectorRange<Annotation> OCMProject::Annotations() const
	{
		return ConstVectorRange<Annotation>{ &m_ProjectData.annotations };
	}


	VectorRange<ObjectIdentifier> OCMProject::SelectedItems()
	{
		return VectorRange<ObjectIdentifier>{ &m_ProjectData.selectedItems };
	}

	ConstVectorRange<ObjectIdentifier> OCMProject::SelectedItems() const
	{
		return ConstVectorRange<ObjectIdentifier>{ &m_ProjectData.selectedItems };
	}




	const std::vector<ObjectIdentifier>& OCMProject::GetSelectedItems() const
	{
		return m_ProjectData.selectedItems;
	}

	const std::vector<Annotation>& OCMProject::projectAnnotations() const
	{
		return m_ProjectData.annotations;
	}


	const string& OCMProject::projectName() const
	{
		return m_ProjectData.projectName;
	}

	const OCMActorData* OCMProject::FindActor(uint32 id) const
	{
		auto it = m_ProjectData.actorData.find(id);
		if (it == m_ProjectData.actorData.end())
		{
			return nullptr;
		}

		return &it->second;
	}

	const OCMActorData* OCMProject::FindActor(string label) const
	{
		for (const OCMActorData& actor : Actors())
		{
			if (actor.label == label)
			{
				return &actor;
			}
		}

		return nullptr;
	}


	const std::vector<string>& OCMProject::labels() const
	{
		return m_ProjectData.labels;
	}

	const std::map<string, uint32>& OCMProject::labelColors() const
	{
		return m_ProjectData.labelColors;
	}


	const float32 OCMProject::masterVolume() const
	{
		return m_ProjectData.volume;
	}

	const Annotation* OCMProject::FindAnnotation(ObjectIdentifier identifier) const
	{
		std::vector<app::Annotation>::const_iterator it;

		if (identifier.actorID == 0)
		{
			it = std::find_if(
				m_ProjectData.annotations.begin(),
				m_ProjectData.annotations.end(),
				[&](const Annotation& a)
				{
					return a.id == identifier.id;
				}
			);

			if (it == m_ProjectData.annotations.end()) return nullptr;
			return &it[0];
		}
		else
		{
			// Retrieve the actor.
			const OCMActorData* actor = FindActor(identifier.actorID);
			if (!actor) return nullptr;

			// Find keyframe annotation for actor.
			auto it = std::find_if(
				actor->annotations.begin(),
				actor->annotations.end(),
				[&](const Annotation& a)
				{
					return a.id == identifier.id;
				}
			);

			if (it == actor->annotations.end()) return nullptr;

			return &it[0];
		}
	}


	bool OCMProject::FindFirstAnnotation(ObjectIdentifier& idOut) const
	{
		int64 min = INT64_MAX;

		// Find the first annotation for the project annotations.
		if (projectAnnotations().size() > 0)
		{
			const Annotation& annotation = projectAnnotations()[0];
			min = annotation.start;
			idOut = ObjectIdentifier{ annotation.id, 0 };
		}

		// Go over each of the actors and select the earliest annotation in the project.
		for (const OCMActorData& data : Actors())
		{
			// Skip if no annotations.
			if (data.annotations.size() == 0) continue;

			// Retrieve earliest annotation for the actor.
			const Annotation& annotation = data.annotations[0];
			// Skip if not smallest.
			if (annotation.start - data.playbackOffset >= min) continue;

			min = annotation.start - data.playbackOffset;
			idOut = ObjectIdentifier{ annotation.id, data.actorID };
		}

		return min != INT64_MAX;
	}

	bool OCMProject::FindLastAnnotation(ObjectIdentifier& idOut) const
	{
		int64 max = INT64_MIN;

		// Find the latest annotation for the project annotations.
		if (projectAnnotations().size() > 0)
		{
			const Annotation& annotation = projectAnnotations().back();
			max = annotation.start;
			idOut = ObjectIdentifier{ annotation.id, 0 };
		}

		// Go over each of the actors and select the latest annotation in the project.
		for (const OCMActorData& data : Actors())
		{
			// Skip if no annotations.
			if (data.annotations.size() == 0) continue;

			// Retrieve latest annotation for the actor.
			const Annotation& annotation = data.annotations.back();
			// Skip if not largest.
			if (annotation.start - data.playbackOffset <= max) continue;

			max = annotation.start - data.playbackOffset;
			idOut = ObjectIdentifier{ annotation.id, data.actorID };
		}

		return max != INT64_MIN;
	}


	bool OCMProject::FindNextAnnotation(ObjectIdentifier current, ObjectIdentifier& idOut) const
	{
		// Go over each of the annotations in the project.
		const Annotation* annotation = FindAnnotation(current);
		if (!annotation) return false;

		ObjectIdentifier nextIdentifier;
		const Annotation* nextAnnotation = nullptr;
		int64 nextPlaybackOffset = 0;

		// Search in the project annotations.
		if (FindNextAnnotation(current, 0, nextIdentifier))
		{
			nextAnnotation = FindAnnotation(nextIdentifier);
			nextPlaybackOffset = 0;		// Always 0 for project.
			idOut = nextIdentifier;
		}

		// Search in the actors.
		for (const uint32 actorID : ActorIDs())
		{
			if (FindNextAnnotation(current, actorID, nextIdentifier))
			{
				// Retrieve the annotation.
				const Annotation* candidate = FindAnnotation(nextIdentifier);
				const OCMActorData* candidateActor = FindActor(actorID);

				if (!nextAnnotation)
				{
					nextAnnotation = candidate;
					nextPlaybackOffset = candidateActor->playbackOffset;
					idOut = nextIdentifier;
					continue;
				}

				// Skip if the new candidate starts later than the current candidate.
				if (candidate->start - candidateActor->playbackOffset >= nextAnnotation->start - nextPlaybackOffset) continue;

				// Set new candidate.
				nextAnnotation = candidate;
				nextPlaybackOffset = candidateActor->playbackOffset;
				idOut = nextIdentifier;
			}
		}

		// Return if found any.
		return nextAnnotation != nullptr;
	}

	bool OCMProject::FindNextAnnotation(ObjectIdentifier current, uint32 actorID, ObjectIdentifier& idOut) const
	{
		// Find the current annotation.
		const Annotation* annotation = FindAnnotation(current);
		if (!annotation) return false;

		// Find the actor for the annotation.
		const OCMActorData* currentActor = FindActor(current.actorID);
		int64 currentPlaybackOffset = currentActor ? currentActor->playbackOffset : 0;

		// Retrieve data for actor.
		const OCMActorData* actor = FindActor(actorID);

		// Actor could not be found and we are not looking for the project.
		if (!actor && actorID != 0) return false;

		int64 playbackOffset = actor ? actor->playbackOffset : 0;
		std::vector<Annotation> annotations = actor ? actor->annotations : m_ProjectData.annotations;

		// Set the actor id.
		idOut.actorID = actorID;

		return FindNextAnnotation(annotation->start - currentPlaybackOffset, playbackOffset, annotations, idOut.id);
	}


	bool OCMProject::FindPreviousAnnotation(ObjectIdentifier current, ObjectIdentifier& idOut) const
	{
		// Go over each of the annotations in the project.
		const Annotation* annotation = FindAnnotation(current);
		if (!annotation) return false;

		ObjectIdentifier previousIdentifier;
		const Annotation* previousAnnotation = nullptr;
		int64 previousPlaybackOffset = 0;

		// Search in the project annotations.
		if (FindPreviousAnnotation(current, 0, previousIdentifier))
		{
			previousAnnotation = FindAnnotation(previousIdentifier);
			previousPlaybackOffset = 0;		// Always 0 for project.
			idOut = previousIdentifier;
		}

		// Search in the actors.
		for (const uint32 actorID : ActorIDs())
		{
			if (FindPreviousAnnotation(current, actorID, previousIdentifier))
			{
				// Retrieve the annotation.
				const Annotation* candidate = FindAnnotation(previousIdentifier);
				const OCMActorData* candidateActor = FindActor(actorID);

				if (!previousAnnotation)
				{
					previousAnnotation = candidate;
					previousPlaybackOffset = candidateActor->playbackOffset;
					idOut = previousIdentifier;
					continue;
				}

				// Skip if the new candidate starts earlier than the current candidate.
				if (candidate->start - candidateActor->playbackOffset <= previousAnnotation->start - previousPlaybackOffset) continue;

				// Set new candidate.
				previousAnnotation = candidate;
				previousPlaybackOffset = candidateActor->playbackOffset;
				idOut = previousIdentifier;
			}
		}

		// Return if found any.
		return previousAnnotation != nullptr;
	}

	bool OCMProject::FindPreviousAnnotation(ObjectIdentifier current, uint32 actorID, ObjectIdentifier& idOut) const
	{
		// Find the current annotation.
		const Annotation* annotation = FindAnnotation(current);
		if (!annotation) return false;

		// Find the actor for the annotation.
		const OCMActorData* currentActor = FindActor(current.actorID);
		int64 currentPlaybackOffset = currentActor ? currentActor->playbackOffset : 0;

		// Retrieve data for actor.
		const OCMActorData* actor = FindActor(actorID);

		// Actor could not be found and we are not looking for the project.
		if (!actor && actorID != 0) return false;

		int64 playbackOffset = actor ? actor->playbackOffset : 0;
		std::vector<Annotation> annotations = actor ? actor->annotations : m_ProjectData.annotations;

		// Set the actor id.
		idOut.actorID = actorID;

		return FindPreviousAnnotation(annotation->start - currentPlaybackOffset, playbackOffset, annotations, idOut.id);
	}


}; // End of namespace app.