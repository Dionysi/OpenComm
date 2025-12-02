#include "AnnotationState.h"

#include "OpenComm.h"
#include "MediaPlayerState.h"
#include "DefaultState.h"
#include "LLMChatState.h"

#include "app/app_states/AppStateMachine.h"
#include "app/app_states/states/TranscriptionState.h"

#include "app/utilities/FileDialogUtils.h"
#include "app/utilities/StringUtils.h"
#include "app/utilities/IteratorUtils.h"
#include "app/utilities/PTSFormatUtils.h"

#include "app/gui/annotation/AnnotationOverviewGui.h"

#include "core/error/Message.h"
#include "core/error/FatalError.h"
#include "core/debug/Log.h"

#include <IconFontCppHeaders/IconsFontAwesome7.h>
#include <IconFontCppHeaders/IconsCodicons.h>
#include <iostream>
#include <filesystem>

#include "overlays/UnsavedChangesOverlayState.h"
#include "overlays/ConfirmationOverlayState.h"
#include "overlays/DropdownOverlayState.h"
#include "overlays/TextInputOverlayState.h"
#include "overlays/ColorPickerOverlayState.h"

#include <ImGui/imgui.h>
#include "app/gui/widgets/ReorderList.h"

namespace app
{

	bool AnnotationState::SetupMediaPlayerStateOnLoadProject(OCMProject& project)
	{
		// Try to fetch the media player state from the state machine.
		MediaPlayerState* mps = RetrieveMediaPlayerState();

		if (mps)
		{
			OpenComm::StateMachine().SwapState<MediaPlayerState>(nullptr);
		}

		// Add media player state to state machine.
		OpenComm::StateMachine().PushState(std::make_unique<MediaPlayerState>());
		mps = RetrieveMediaPlayerState();

		// Set the general properties for the project.
		mps->SetMasterVolume(project.masterVolume());

		// Go over each actor in the project. 
		for (OCMActorData& actor : project.Actors())
		{
			// Check if media path exists. Otherwise, have user select media file.
			if (!std::filesystem::exists(actor.mediaPath))
			{
				core::DisplayWarning("Missing file", "File not found for actor: %s\n%s\nSelect file from disk.", actor.label.c_str(), actor.mediaPath.c_str());
				if (!FileDialogUtils::SelectSingleFileDialog(actor.mediaPath, "File", FileDialogUtils::GetSupportedMediaExtensions()))
				{
					return false;
				}
			}

			// Add a media player for each actor.
			std::unique_ptr<MediaPlayer> player = MediaPlayer::Create(actor.mediaPath);

			// Prompt the user to find the correct media file for the actor.
			if (!player)
			{
				if (!FileDialogUtils::SelectSingleFileDialog
				(
					actor.mediaPath,
					actor.label,
					FileDialogUtils::GetSupportedMediaExtensions()
				))
				{
					return false;
				}

				// One more change to create the media player.
				player = MediaPlayer::Create(actor.mediaPath);
				if (!player) return false;
			}

			// Set the media player id.
			actor.mediaPlayerID = player->GetID();

			// Set properties for media player.
			player->SetVolume(actor.volume * project.masterVolume());
			player->SetPlaybackOffset(actor.playbackOffset);
			actor.muted ? player->Mute() : player->UnMute();

			// Add player to media player state.
			mps->AddMediaPlayer(std::move(player));
		}


		return true;
	}

	AnnotationState::AnnotationState(std::unique_ptr<OCMProject> project, bool createActors)
		: m_Project(std::move(project))
	{
		// From this point on we may assume that the AppStateMachine contains a MediaPlayerState 
		// since this is always added in the AnnotationState::CreateXXX functions.

		// Construct new actors from the currently loaded media.
		if (createActors) CreateActorsFromMedia();

		SetMenuItems();

		// Setup the gui state for the project and actors.
		SetupProjectGuiState();
		for (const uint32& actorID : m_Project->ActorIDs())
		{
			SetupActorGuiState(actorID);
		}

		// Setup timeline tool context.
		SetupTimelineGuiContext();

		// Set the pts to the start of the media.
		OnSeekCallback(m_TimelineGuiCtx.minPts);
	}


	void AnnotationState::SetMenuItems()
	{

		// Actor-related menu items.
		{
			// Add actor.
			MenuItem addActorItem{};
			addActorItem.label = string(ICON_FA_PERSON_CIRCLE_PLUS " Add");
			addActorItem.enabled = &s_MenuItemEnabled;
			addActorItem.selected = nullptr;
			addActorItem.onClick = [&]() { AddActor(); };
			addActorItem.shortcut = {};


			// Remove actor.
			MenuItem removeActorItem{};
			removeActorItem.label = string(ICON_FA_PERSON_CIRCLE_MINUS " Remove");
			removeActorItem.enabled = &s_MenuItemEnabled;
			removeActorItem.selected = nullptr;
			removeActorItem.onClick = [&]()
				{
					DropdownOverlayStateParams params;
					params.title = string("Remove actor");
					params.dropdownLabel = string("Actor");
					params.selected = 0;

					params.onCancel = []() {};

					for (const OCMActorData& actor : m_Project->Actors())
					{
						params.options.push_back(actor.label);
					}

					params.onContinue = [&](int32 selected, std::vector<string>options)
						{
							// Find the corresponding actor.
							const OCMActorData* actor = m_Project->FindActor(options[selected]);

							if (!actor) return;

							// Remove the actor from the project.
							RemoveActor(actor->actorID);
						};

					OpenComm::StateMachine().PushState(std::make_unique<DropdownOverlayState>(params));
				};

			removeActorItem.shortcut = {};

			MenuItem actorGroupItem{};
			actorGroupItem.label = string(ICON_FA_PERSON " Actor");
			actorGroupItem.enabled = &s_MenuItemEnabled;
			actorGroupItem.selected = nullptr;
			actorGroupItem.onClick = []() {};
			actorGroupItem.shortcut = {};
			actorGroupItem.subMenu = { addActorItem, removeActorItem };
			AddMenuItem(m_ProjectGroupLabel, actorGroupItem);
		}



		// View label overview.
		MenuItem labelOverviewItem{};
		labelOverviewItem.label = string(ICON_FA_TAG " View labels");
		labelOverviewItem.enabled = &s_MenuItemEnabled;
		labelOverviewItem.selected = &m_DisplayLabelOverviewGui;
		labelOverviewItem.onClick = [&]() {};
		labelOverviewItem.shortcut = {};
		AddMenuItem(m_ViewGroupLabel, labelOverviewItem);


		// Save project.
		MenuItem saveProjectItem{};
		saveProjectItem.label = string(ICON_FA_FLOPPY_DISK " Save");
		saveProjectItem.enabled = &s_MenuItemEnabled;
		saveProjectItem.selected = nullptr;
		saveProjectItem.onClick = [&]() { m_Project->Save(); };
		saveProjectItem.shortcut = { { core::Key::LeftControl, core::KeyState::Down }, { core::Key::S, core::KeyState::Pressed } };
		AddMenuItem(m_FileGroupLabel, saveProjectItem);


		// Save project as.
		MenuItem saveProjectAsItem{};
		saveProjectAsItem.label = string(ICON_FA_FLOPPY_DISK " Save as");
		saveProjectAsItem.enabled = &s_MenuItemEnabled;
		saveProjectAsItem.selected = nullptr;
		saveProjectAsItem.onClick = [&]() { m_Project->SaveAs(); };
		saveProjectAsItem.shortcut =
		{
			{ core::Key::LeftShift,   core::KeyState::Down },
			{ core::Key::LeftControl, core::KeyState::Down },
			{ core::Key::S,           core::KeyState::Pressed }
		};
		AddMenuItem(m_FileGroupLabel, saveProjectAsItem);


		// Unload project.
		MenuItem unloadProjectItem{};
		unloadProjectItem.label = string(ICON_FA_RIGHT_FROM_BRACKET " Unload project");
		unloadProjectItem.enabled = &s_MenuItemEnabled;
		unloadProjectItem.selected = nullptr;
		unloadProjectItem.onClick = [&]() { UnloadProject(); };
		unloadProjectItem.shortcut = {};
		AddMenuItem(m_FileGroupLabel, unloadProjectItem);

		// Annotation-related menu items.
		{
			// Add keyframe annotation.
			MenuItem addKeyframeAnnotationItem{};
			addKeyframeAnnotationItem.label = string(ICON_FA_DIAMOND " Add keyframe");
			addKeyframeAnnotationItem.enabled = &s_MenuItemEnabled;
			addKeyframeAnnotationItem.selected = nullptr;
			addKeyframeAnnotationItem.onClick = [&]() { SetupAddAnnotationState(true); };
			addKeyframeAnnotationItem.shortcut =
			{
				core::KeyStroke { core::Key::LeftControl,  core::KeyState::Down },
				core::KeyStroke { core::Key::K,            core::KeyState::Pressed }
			};

			// Add timespan annotation.
			MenuItem addTimespanAnnotationItem{};
			addTimespanAnnotationItem.label = string(ICON_FA_ARROWS_LEFT_RIGHT_TO_LINE " Add timespan");
			addTimespanAnnotationItem.enabled = &s_MenuItemEnabled;
			addTimespanAnnotationItem.selected = nullptr;
			addTimespanAnnotationItem.onClick = [&]() { SetupAddAnnotationState(false); };
			addTimespanAnnotationItem.shortcut =
			{
				core::KeyStroke { core::Key::LeftControl,  core::KeyState::Down },
				core::KeyStroke { core::Key::T,            core::KeyState::Pressed }
			};

			// Merge selected annotations.
			MenuItem mergeSelectedAnnotationsItem{};
			mergeSelectedAnnotationsItem.label = string(ICON_CI_MERGE " Merge selected");
			mergeSelectedAnnotationsItem.enabled = &s_MenuItemEnabled;
			mergeSelectedAnnotationsItem.selected = nullptr;
			mergeSelectedAnnotationsItem.onClick = [&]() { MergeSelectedAnnotations(); };
			mergeSelectedAnnotationsItem.shortcut =
			{
				core::KeyStroke { core::Key::LeftControl,  core::KeyState::Down },
				core::KeyStroke { core::Key::M,            core::KeyState::Pressed },
			};

			MenuItem annotationsGroupItem{};
			annotationsGroupItem.label = string(ICON_FA_TICKET_SIMPLE " Annotations");
			annotationsGroupItem.enabled = &s_MenuItemEnabled;
			annotationsGroupItem.selected = nullptr;
			annotationsGroupItem.onClick = []() {};
			annotationsGroupItem.shortcut = {};
			annotationsGroupItem.subMenu = { addKeyframeAnnotationItem, addTimespanAnnotationItem, mergeSelectedAnnotationsItem };
			AddMenuItem(m_ProjectGroupLabel, annotationsGroupItem);
		}

		MenuItem autoFocusItem{};
		autoFocusItem.label = string(ICON_FA_ARROWS_TO_EYE " Auto focus timeline");
		autoFocusItem.enabled = &s_MenuItemEnabled;
		autoFocusItem.selected = &m_AutoFocusMedia;
		autoFocusItem.onClick = []() {};
		autoFocusItem.shortcut =
		{
			core::KeyStroke
			{
				core::Key::LeftShift,
				core::KeyState::Down
			},
			core::KeyStroke
			{
				core::Key::F,
				core::KeyState::Pressed
			}
		};
		AddMenuItem(m_MediaGroupLabel, autoFocusItem);

		MenuItem autoMuteItem{};
		autoMuteItem.label = string(ICON_FA_VOLUME_XMARK " Auto mute");
		autoMuteItem.enabled = &s_MenuItemEnabled;
		autoMuteItem.selected = &m_AutoMuteActors;
		autoMuteItem.onClick = []() {};
		autoMuteItem.shortcut =
		{
			core::KeyStroke
			{
				core::Key::LeftShift,
				core::KeyState::Down
			},
			core::KeyStroke
			{
				core::Key::M,
				core::KeyState::Pressed
			}
		};
		AddMenuItem(m_MediaGroupLabel, autoMuteItem);
	}

	void AnnotationState::CreateActorsFromMedia()
	{
		MediaPlayerState* mediaState = RetrieveMediaPlayerState();
		std::vector<uint32> mediaPlayerIDs;


		// Construct an actor for each of the media players currently active.
		for (const uint32& id : mediaState->MediaPlayerIDs())
		{
			ActorCreateData createData;
			mediaState->GetMediaPath(id, createData.mediaPath);
			createData.label = StringUtils::ExtractFileNameFromUrl(createData.mediaPath);
			mediaState->GetPlaybackOffset(id, createData.playbackOffset);
			createData.mediaPlayerID = id;
			mediaState->GetVolume(id, createData.volume);
			mediaState->GetMuted(id, createData.muted);

			// Add the actor to the project.
			if (m_Project->AddActor(createData,
				[&](uint32 actorID, string mediaPath, uint32& mediaPlayerID) { return OnActorAddCallback(actorID, mediaPath, mediaPlayerID); },
				[&](uint32 actorID, uint32 mediaPlayerID) { return OnActorRemoveCallback(actorID, mediaPlayerID); }))
			{
				// Successfully added actor to the project. 
				continue;
			}

			// Failed to add actor to the project. Add media player id to be removed from the project later on.
			mediaPlayerIDs.push_back(id);
		}

		// Remove each media player for which we could not construct an actor.
		for (const uint32& id : mediaPlayerIDs)
		{
			mediaState->RemoveMediaPlayer(id);
		}
	}



	// Setup actor gui.

	void AnnotationState::SetupTimelineGuiContext()
	{

		// State should always exist since the CreateXXX functions always call SetupMediaPlayerState(...). 
		MediaPlayerState* state = RetrieveMediaPlayerState();
		m_TimelineGuiCtx.masterVolume = m_Project->masterVolume();
		m_TimelineGuiCtx.minPts = state->MinPts();
		m_TimelineGuiCtx.maxPts = state->MaxPts();
	}


	void AnnotationState::SetupActorGuiState(uint32 actorID)
	{
		// Check if gui data exists for the actor.
		if (m_ActorGuiData.find(actorID) != m_ActorGuiData.end())
		{
			return;
		}


		// Retrieve the media player id for the actor.
		const OCMActorData* actorData = m_Project->FindActor(actorID);
		uint32 playerID = actorData->mediaPlayerID;
		MediaPlayerState* mediaPlayerState = RetrieveMediaPlayerState();


		// Setup the gui data.
		ImGuiEx::ActorGuiData guiData{};

		guiData.actorParams.actorID = actorID;
		guiData.actorParams.hasAudio = mediaPlayerState->HasAudioPlayer(playerID);
		guiData.actorParams.hasVideo = mediaPlayerState->HasVideoPlayer(playerID);
		guiData.actorParams.label = actorData->label;
		guiData.actorParams.minVolume = 0.0f;
		guiData.actorParams.maxVolume = 4.0f;
		mediaPlayerState->GetMuted(playerID, guiData.actorParams.muted);
		mediaPlayerState->GetPlaybackOffset(playerID, guiData.actorParams.playbackOffset);
		guiData.actorParams.showThumbnails = false;
		guiData.actorParams.showVideoPlayer = mediaPlayerState->HasVideoPlayer(playerID);
		mediaPlayerState->GetVolume(playerID, guiData.actorParams.volume);
		guiData.actorParams.displayPlaybackOffsetButton = true;

		guiData.actorParams.onToggleMute = [&](uint32 actorID) { OnToggleMuteCallback(actorID); };
		guiData.actorParams.onToggleMuteOthers = [&](uint32 actorID) { OnToggleMuteOthersCallback(actorID); };
		guiData.actorParams.onToggleThumbnails = [&](uint32 actorID) { OnToggleThumbnailsCallback(actorID); };
		guiData.actorParams.onToggleVideoPlayer = [&](uint32 actorID) { OnToggleVideoPlayerCallback(actorID); };
		guiData.actorParams.onVolumeChange = [&](uint32 actorID, float32 volume) { OnVolumeChangeCallback(actorID, volume); };
		guiData.actorParams.onVolumeChangeEnd = [&](uint32 actorID, float32 volume) { OnVolumeChangeEndCallback(actorID, volume); };
		guiData.actorParams.onLabelChangePressed = [&](uint32 actorID) { OnActorLabelChangeCallback(actorID); };
		guiData.actorParams.onPlaybackOffsetChange = [&](uint32 actorID, int64 delta) { return OnPlaybackOffsetChangeCallback(actorID, delta); };
		guiData.actorParams.onPlaybackOffsetChangeEnd = [&](uint32 actorID, int64 delta) { return OnPlaybackOffsetChangeEndCallback(actorID, delta); };

		// Setup the actor gui layers.
		guiData.layers.push_back(SetupActorAudioWaveLayer(actorID));
		guiData.layers.push_back(SetupActorThumbnailLayer(actorID));
		guiData.layers.push_back(SetupActorScrubberLayer(actorID));
		guiData.layers.push_back(SetupActorAnnotationLayer(actorID));

		// Check for actor to see if it has a video/audio and disable thumbnail/audio wave layer accordingly.
		if (mediaPlayerState->HasAudioPlayer(actorData->mediaPlayerID))
		{
			guiData.actorParams.showThumbnails = false;
			for (std::unique_ptr<ImGuiEx::TimelineGuiLayer>& layer : guiData.layers)
			{
				ImGuiEx::ThumbnailLayer* thmbLayer = dynamic_cast<ImGuiEx::ThumbnailLayer*>(layer.get());

				if (thmbLayer)
				{
					thmbLayer->active = false;
					break;
				}
			}
		}
		else
		{
			guiData.actorParams.showThumbnails = true;
			for (std::unique_ptr<ImGuiEx::TimelineGuiLayer>& layer : guiData.layers)
			{
				ImGuiEx::AudioWaveLayer* audioWaveLayer = dynamic_cast<ImGuiEx::AudioWaveLayer*>(layer.get());

				if (audioWaveLayer)
				{
					audioWaveLayer->active = false;
					break;
				}
			}
		}

		m_ActorGuiData[actorID] = std::move(guiData);
	}

	std::unique_ptr<ImGuiEx::InvisibleScrubberLayer> AnnotationState::SetupActorScrubberLayer(uint32 actorID)
	{
		return std::make_unique< ImGuiEx::InvisibleScrubberLayer>
			(
				[&](int64 pts) { OnNoSeekCallback(pts); },
				[&](int64 pts) { OnSeekCallback(pts); }
			);
	}

	std::unique_ptr<ImGuiEx::AudioWaveLayer> AnnotationState::SetupActorAudioWaveLayer(uint32 actorID)
	{
		MediaPlayerState* state = RetrieveMediaPlayerState();
		uint32 playerID = m_Project->FindActor(actorID)->mediaPlayerID;

		int64 duration;
		state->GetDuration(playerID, duration);

		AudioData audioData;
		state->GetAudioData(playerID, audioData);

		return std::make_unique<ImGuiEx::AudioWaveLayer>(audioData, duration, &m_ActorGuiData[actorID].actorParams.volume);
	}

	std::unique_ptr<ImGuiEx::ThumbnailLayer> AnnotationState::SetupActorThumbnailLayer(uint32 actorID)
	{
		MediaPlayerState* state = RetrieveMediaPlayerState();
		uint32 playerID = m_Project->FindActor(actorID)->mediaPlayerID;
		// Retrieve media duration.
		int64 duration;
		state->GetDuration(playerID, duration);

		// Extract the thumbnails for the video player.
		FrameDisplayData videoData;
		state->GetFrameDisplayData(playerID, videoData);

		// Compute thumbnail size.
		uint32 width = uint32((float32)videoData.frameWidth * (ImGuiEx::GetActorTimelineGuiHeight() / (float32)videoData.frameHeight));
		uint32 height = ImGuiEx::GetActorTimelineGuiHeight();

		// Extract a maximum of 96 thumbnails.
		constexpr int64 maxThumbnails = 96;
		int64 interval = std::max(1000ll, (int64)duration / maxThumbnails);

		// Construct the thumbnail layer.
		return std::make_unique<ImGuiEx::ThumbnailLayer>(m_Project->FindActor(actorID)->mediaPath, width, height, interval);
	}

	std::unique_ptr<ImGuiEx::AnnotationOverlayLayer> AnnotationState::SetupActorAnnotationLayer(uint32 actorID)
	{
		ImGuiEx::AnnotationOverlayLayerParams params{};
		params.annotations = &m_Project->FindActor(actorID)->annotations;
		params.selected = &m_Project->GetSelectedItems();
		params.labelColors = &m_Project->labelColors();
		params.onAnnotationChange = [&](ObjectIdentifier id, int64 a, int64 b) { OnAnnotationChangeCallback(id, a, b); };
		params.onAnnotationChangeEnd = [&](ObjectIdentifier id, int64 a, int64 b) { OnAnnotationChangeEndCallback(id, a, b); };
		params.onSelect = [&](ObjectIdentifier id) { OnToggleSelectedCallback(id); };
		params.onBulkSelect = [&](std::vector<ObjectIdentifier> ids) { OnBulkSelectCallback(ids); };

		return std::make_unique<ImGuiEx::AnnotationOverlayLayer>(params);
	}



	// Setup project gui.

	void AnnotationState::SetupProjectGuiState()
	{
		// Check if gui data exists for the actor.
		if (m_ActorGuiData.find(0) != m_ActorGuiData.end())
		{
			m_ActorGuiData.erase(m_ActorGuiData.find(0));
		}

		MediaPlayerState* state = RetrieveMediaPlayerState();


		// Setup the gui data.
		ImGuiEx::ActorGuiData guiData{};

		guiData.actorParams.actorID = 0;
		guiData.actorParams.hasAudio = true;					// Enable audio controls for project.
		guiData.actorParams.hasVideo = false;
		guiData.actorParams.label = m_Project->projectName();
		guiData.actorParams.minVolume = 0.0f;
		guiData.actorParams.maxVolume = 4.0f;
		guiData.actorParams.muted = state->GetAllMuted();
		guiData.actorParams.playbackOffset = 0;
		guiData.actorParams.showThumbnails = false;
		guiData.actorParams.showVideoPlayer = false;
		guiData.actorParams.volume = state->GetMasterVolume();
		guiData.actorParams.displayPlaybackOffsetButton = false;

		guiData.actorParams.onToggleMute = [&](uint32 actorID) { OnToggleMuteAllCallback(); };
		guiData.actorParams.onToggleMuteOthers = [&](uint32 actorID) { OnToggleMuteAllCallback(); };
		guiData.actorParams.onToggleThumbnails = [&](uint32 actorID) {};
		guiData.actorParams.onToggleVideoPlayer = [&](uint32 actorID) {};
		guiData.actorParams.onVolumeChange = [&](uint32 actorID, float32 volume) { OnVolumeChangeCallback(actorID, volume); };
		guiData.actorParams.onVolumeChangeEnd = [&](uint32 actorID, float32 volume) { OnVolumeChangeEndCallback(actorID, volume); };
		guiData.actorParams.onLabelChangePressed = [&](uint32 actorID) { OnActorLabelChangeCallback(actorID); };

		// Setup the project gui layers.
		guiData.layers.push_back(SetupProjectScrubberLayer());
		guiData.layers.push_back(SetupProjectAnnotationLayer());

		m_ActorGuiData[0] = std::move(guiData);
	}

	std::unique_ptr<ImGuiEx::ScrubberLayer> AnnotationState::SetupProjectScrubberLayer()
	{
		return std::make_unique<ImGuiEx::ScrubberLayer>
			(
				[&](int64 pts) { OnNoSeekCallback(pts); },
				[&](int64 pts) { OnSeekCallback(pts); }
			);
	}

	std::unique_ptr<ImGuiEx::AnnotationOverlayLayer> AnnotationState::SetupProjectAnnotationLayer()
	{
		ImGuiEx::AnnotationOverlayLayerParams params{};
		params.annotations = &m_Project->projectAnnotations();
		params.selected = &m_Project->GetSelectedItems();
		params.labelColors = &m_Project->labelColors();
		params.onAnnotationChange = [&](ObjectIdentifier id, int64 a, int64 b) { OnAnnotationChangeCallback(id, a, b); };
		params.onAnnotationChangeEnd = [&](ObjectIdentifier id, int64 a, int64 b) { OnAnnotationChangeEndCallback(id, a, b); };
		params.onSelect = [&](ObjectIdentifier id) { OnToggleSelectedCallback(id); };
		params.onBulkSelect = [&](std::vector<ObjectIdentifier> ids) { OnBulkSelectCallback(ids); };

		return std::make_unique<ImGuiEx::AnnotationOverlayLayer>(params);
	}


	void AnnotationState::UpdateMediaGuiState()
	{
		MediaPlayerState* mediaPlayerState = RetrieveMediaPlayerState();

		// Update actor states.
		for (const uint32& actorID : m_Project->ActorIDs())

		{
			// Actor was not found in gui data.
			if (m_ActorGuiData.find(actorID) == m_ActorGuiData.end())
			{
				ERROR("AnnotationState::UpdateMediaGuiState(): Failed to find actor with ID %d", actorID);
			}

			// Retrieve the actor data from the project and for the gui.
			const OCMActorData& actorProjectData = *m_Project->FindActor(actorID);
			ImGuiEx::ActorGuiParams& actorGuiData = m_ActorGuiData[actorID].actorParams;

			// Update all gui-related values.
			actorGuiData.muted = actorProjectData.muted;
			actorGuiData.volume = actorProjectData.volume;
			actorGuiData.label = actorProjectData.label;
			actorGuiData.playbackOffset = actorProjectData.playbackOffset;

			// Update media player values.
			uint32 playerID = actorProjectData.mediaPlayerID;

			float32 volume;
			mediaPlayerState->GetVolume(playerID, volume);
			if (volume != actorProjectData.volume)
			{
				mediaPlayerState->SetPlayerVolume(playerID, actorProjectData.volume);
			}

			if (!m_AutoMuteActors)
			{
				bool muted;
				mediaPlayerState->GetMuted(playerID, muted);
				if (muted != actorProjectData.muted)
				{
					actorProjectData.muted ? mediaPlayerState->MutePlayer(playerID) :
						mediaPlayerState->UnMutePlayer(playerID);
				}
			}

			int64 playbackOffset;
			mediaPlayerState->GetPlaybackOffset(playerID, playbackOffset);
			if (playbackOffset != actorProjectData.playbackOffset)
			{
				mediaPlayerState->SetPlaybackOffset(playerID, actorProjectData.playbackOffset);
			}
		}


		// Update project state.
		if (m_ActorGuiData.find(0) == m_ActorGuiData.end())
		{
			ERROR("AnnotationState::UpdateMediaGuiState(): Failed to find actor with ID %d", 0);
		}
		ImGuiEx::ActorGuiParams& projectGuiData = m_ActorGuiData[0].actorParams;

		// This property - projectGuiData.volume - is used nowhere.
		// We do set it for consistency.
		projectGuiData.volume = m_Project->masterVolume();
		projectGuiData.label = m_Project->projectName();
		projectGuiData.muted = true;

		for (const uint32& id : mediaPlayerState->MediaPlayerIDs())
		{
			bool muted;
			mediaPlayerState->GetMuted(id, muted);

			if (!muted)
			{
				projectGuiData.muted = false;
				break;
			}
		}

		// Update master volume.
		if (m_Project->masterVolume() != mediaPlayerState->GetMasterVolume())
		{
			mediaPlayerState->SetMasterVolume(m_Project->masterVolume());
		}

		SetupTimelineGuiContext();

	}



	// GUI callback functions.

	void AnnotationState::OnToggleMuteCallback(uint32 actorID)
	{
		// Only toggle the GetMuted state here.
		if (!m_Project->ToggleMute(actorID)) return;

		// Update the media player accordingly.
		MediaPlayerState* state = RetrieveMediaPlayerState();
		const OCMActorData* actor = m_Project->FindActor(actorID);
		uint32 playerID = actor->mediaPlayerID;

		if (actor->muted)
		{
			state->MutePlayer(playerID);
		}
		else
		{
			state->UnMutePlayer(playerID);
		}

	}

	void AnnotationState::OnToggleMuteOthersCallback(uint32 actorID)
	{
		bool unmuteOthers = true;

		// Check if ANY media player is currently not GetMuted.
		for (const OCMActorData& actor : m_Project->Actors())
		{
			// Skip current actor.
			if (actor.actorID == actorID) continue;

			// Check if any other actor is not GetMuted.
			if (actor.muted) continue;

			unmuteOthers = false;
			break;
		}


		MediaPlayerState* state = RetrieveMediaPlayerState();

		// Start command chain for undoing/redoing multiple commands at once.
		m_Project->StartCommandChain();

		for (const OCMActorData& actor : m_Project->Actors())
		{
			// Skip current actor.
			if (actor.actorID == actorID) continue;

			// Check if any other actor is not GetMuted.
			if (actor.muted != unmuteOthers) continue;

			// Mute the actor when unmuted.
			if (m_Project->ToggleMute(actor.actorID))
			{
				// Update the media player to match the project state.
				if (actor.muted)
				{
					state->MutePlayer(actor.mediaPlayerID);
				}
				else
				{
					state->UnMutePlayer(actor.mediaPlayerID);
				}
			}
		}

		// Unmute the current actor.
		if (m_Project->FindActor(actorID)->muted)
		{
			if (m_Project->ToggleMute(actorID))
			{
				state->UnMutePlayer(m_Project->FindActor(actorID)->mediaPlayerID);
			}
		}

		m_Project->EndCommandChain();

	}

	void AnnotationState::OnToggleThumbnailsCallback(uint32 actorID)
	{
		ImGuiEx::ActorGuiData& gdata = m_ActorGuiData[actorID];

		// Check if we should enable/disable the thumbnail layer.
		bool showThumbnails = gdata.actorParams.showThumbnails = !gdata.actorParams.showThumbnails;

		// Enable the right layers.
		for (auto& layer : gdata.layers)
		{
			ImGuiEx::ThumbnailLayer* thmbnLayer = dynamic_cast<ImGuiEx::ThumbnailLayer*>(layer.get());
			ImGuiEx::AudioWaveLayer* audioLayer = dynamic_cast<ImGuiEx::AudioWaveLayer*>(layer.get());

			if (thmbnLayer) thmbnLayer->active = showThumbnails;
			if (audioLayer) audioLayer->active = !showThumbnails;
		}
	}

	void AnnotationState::OnToggleVideoPlayerCallback(uint32 actorID)
	{
		ImGuiEx::ActorGuiData& gdata = m_ActorGuiData[actorID];

		uint32 playerID = m_Project->FindActor(actorID)->mediaPlayerID;
		MediaPlayerState* state = RetrieveMediaPlayerState();

		bool displayVideoPlayer = gdata.actorParams.showVideoPlayer = !gdata.actorParams.showVideoPlayer;

		// Set state accordingly.
		displayVideoPlayer ? state->EnableVideoPlayerGui(playerID) : state->DisableVideoPlayerGui(playerID);
	}


	void AnnotationState::OnVolumeChangeCallback(uint32 actorID, float32 volume)
	{
		// Indicate that we are only commiting "mock" changes.
		if (m_MultiFrameCmndCursorPos < 0) m_MultiFrameCmndCursorPos = m_Project->GetCommandCursor();

		m_Project->ChangeVolume(actorID, volume);

		// Whenever we change the master volume, we unmute every actor.
		if (actorID == 0)
		{
			for (const auto& actor : m_Project->Actors())
			{
				if (actor.muted)
				{
					m_Project->ToggleMute(actor.actorID);
				}
			}
		}
		// Whenver we change an actor's volume, we unmute it.
		else
		{
			const OCMActorData* actor = m_Project->FindActor(actorID);
			if (!actor)
			{
				m_Project->ClearStateToCursor(m_MultiFrameCmndCursorPos);
				return;
			}

			if (actor->muted)
			{
				m_Project->ToggleMute(actorID);
			}
		}

	}

	void AnnotationState::OnVolumeChangeEndCallback(uint32 actorID, float32 volume)
	{
		// Clear previous GetVolume change changes.
		m_Project->ClearStateToCursor(m_MultiFrameCmndCursorPos);
		m_MultiFrameCmndCursorPos = -1;


		uint64 cmndCursor = m_Project->GetCommandCursor();
		m_Project->StartCommandChain();
		// Whenever we change the master GetVolume, we unmute every actor.
		if (actorID == 0)
		{
			for (const auto& actor : m_Project->Actors())
			{
				if (actor.muted)
				{
					m_Project->ToggleMute(actor.actorID);
				}
			}
		}
		// Whenver we change an actor's GetVolume, we unmute it.
		else
		{
			const OCMActorData* actor = m_Project->FindActor(actorID);
			if (!actor)
			{
				m_Project->ClearStateToCursor(cmndCursor);
				return;
			}

			if (actor->muted)
			{
				m_Project->ToggleMute(actorID);
			}
		}

		if (!m_Project->ChangeVolume(actorID, volume))
		{
			m_Project->ClearStateToCursor(cmndCursor);
			return;
		}

		m_Project->EndCommandChain();
	}


	int64 AnnotationState::OnPlaybackOffsetChangeCallback(uint32 actorID, int64 delta)
	{
		// Pause the media whenever the user changed the callback.
		MediaPlayerState* state = RetrieveMediaPlayerState();
		state->Pause();

		// Retrieve the actor from the project.
		const OCMActorData* actor = m_Project->FindActor(actorID);
		int64 playbackOffset = actor->playbackOffset + delta;

		if (m_MultiFrameCmndCursorPos < 0) m_MultiFrameCmndCursorPos = m_Project->GetCommandCursor();
		m_Project->AdjustPlaybackOffset(actorID, playbackOffset);

		// Seek in the media player.
		state->SetPlaybackOffset(actor->mediaPlayerID, playbackOffset, false);

		return playbackOffset;
	}

	int64 AnnotationState::OnPlaybackOffsetChangeEndCallback(uint32 actorID, int64 delta)
	{
		// Pause the media whenever the user changed the callback.
		RetrieveMediaPlayerState()->Pause();

		// Retrieve the actor from the project BEFORE clearing the mock commands.
		// Now we may adjust to the final playback offset in a single command. When
		// we would first clear the mock commands, it would revert the playback 
		// offset to its original value. We would then have no way of knowing what
		// the final offset should be as we only know the delta value for the interaction.
		int64 playbackOffset = m_Project->FindActor(actorID)->playbackOffset;

		m_Project->ClearStateToCursor(m_MultiFrameCmndCursorPos);
		m_MultiFrameCmndCursorPos = -1;
		m_Project->AdjustPlaybackOffset(actorID, playbackOffset + delta);

		return playbackOffset;
	}


	void AnnotationState::OnActorLabelChangeCallback(uint32 actorID)
	{
		m_ActorLabelChangeID = actorID;

		TextInputOverlayStateParams params;
		params.title = (actorID == 0) ? string("Change project name") : string("Change actor name");
		params.inputTextLabel = (actorID == 0) ? string("Project name") : string("Actor name");
		params.text = (actorID == 0) ? m_Project->projectName() : m_Project->FindActor(actorID)->label;
		params.maxInputLength = 24;

		// Callbacks.
		params.onCancel = [&]() {};
		params.onContinue = [&](string text)
			{
				(m_ActorLabelChangeID == 0) ?
					m_Project->ChangeProjectName(text) :
					m_Project->ChangeActorName(m_ActorLabelChangeID, text);
			};

		OpenComm::StateMachine().PushState(std::make_unique<TextInputOverlayState>(params));
	}


	void AnnotationState::OnToggleMuteAllCallback()
	{
		bool allMuted = true;
		// Check if ANY media player is currently not GetMuted.
		for (const OCMActorData& actor : m_Project->Actors())
		{
			// Check if any other actor is not GetMuted.
			if (actor.muted) continue;

			allMuted = false;
			break;
		}


		MediaPlayerState* state = RetrieveMediaPlayerState();

		// Start command chain for undoing/redoing multiple commands at once.
		m_Project->StartCommandChain();
		for (const OCMActorData& actor : m_Project->Actors())
		{

			// Check if any other actor is not GetMuted.
			if (actor.muted != allMuted) continue;

			// Mute the actor when unmuted.
			if (m_Project->ToggleMute(actor.actorID))
			{
				// Update media player according to new state.
				if (actor.muted)
				{
					state->MutePlayer(actor.mediaPlayerID);
				}
				else
				{
					state->UnMutePlayer(actor.mediaPlayerID);
				}
			}


		}
		m_Project->EndCommandChain();
	}


	void AnnotationState::OnNoSeekCallback(int64 pts)
	{
		MediaPlayerState* state = RetrieveMediaPlayerState();
		state->Pause();
		state->SetPtsNoSeek(pts);
	}

	void AnnotationState::OnSeekCallback(int64 pts)
	{
		MediaPlayerState* state = RetrieveMediaPlayerState();
		state->Seek(pts);
	}


	void AnnotationState::OnAnnotationChangeCallback(ObjectIdentifier identifier, int64 start, int64 end)
	{
		// Indicate that we are only commiting "mock" changes.
		if (m_MultiFrameCmndCursorPos < 0) m_MultiFrameCmndCursorPos = m_Project->GetCommandCursor();
		m_Project->AdjustAnnotationStartEnd(identifier, start, end);
	}

	void AnnotationState::OnAnnotationChangeEndCallback(ObjectIdentifier identifier, int64 start, int64 end)
	{
		// Clear all previous mock changes for single undo/redo.
		m_Project->ClearStateToCursor(m_MultiFrameCmndCursorPos);
		m_MultiFrameCmndCursorPos = -1;
		m_Project->AdjustAnnotationStartEnd(identifier, start, end);
	}


	void AnnotationState::OnToggleSelectedCallback(ObjectIdentifier identifier)
	{
		core::InputHandler& handler = OpenComm::Window().GetInputHandler();
		bool shft = handler.KeyDown(core::Key::LeftShift) || handler.KeyDown(core::Key::RightShift);


		m_Project->StartCommandChain();


		// Deselect all other items.
		if (!m_Project->IsItemSelected(identifier) && !shft)
		{
			m_Project->DeselectAllItems();
		}

		// Togle the selected item. 
		m_Project->ToggleSelectItem(identifier);

		// End the command chain.
		m_Project->EndCommandChain();


	}

	void AnnotationState::OnBulkSelectCallback(std::vector<ObjectIdentifier> ids)
	{
		// Check empty.
		if (ids.empty()) return;

		// Add each currently unselected item to the selection list.
		uint64 cmndCursor = m_Project->GetCommandCursor();
		m_Project->StartCommandChain();

		int32 nbSelected = 0;

		for (const ObjectIdentifier& id : ids)
		{
			if (!m_Project->IsItemSelected(id))
			{
				m_Project->ToggleSelectItem(id);
				nbSelected++;
			}
		}

		// If none was added to selection, discard command chain.
		if (nbSelected == 0)
		{
			m_Project->ClearStateToCursor(cmndCursor);
			return;
		}

		// Finalize command chain and commit to the history.
		m_Project->EndCommandChain();
	}

	void AnnotationState::OnAnnotationAddCallback(uint32 actorID, int64 start, int64 end)
	{
		// Add annotation to project.
		uint32 dummy;
		m_Project->AddAnnotation(actorID, { 0, start, end }, dummy);
	}


	bool AnnotationState::OnActorAddCallback(uint32 actorID, string mediaPath, uint32& mediaPlayerID)
	{
		// Check if a media player exists for the actor.
		// We may already query the project for the actor data
		// since this is added before the callback function finishes.
		// If this callback function fails, the OCMProject internally
		// removes the actor data.
		const OCMActorData* actor = m_Project->FindActor(actorID);

		if (!actor) return false; // Something went wrong.

		// Check if the actor already contains a media player.
		MediaPlayerState* mediaPlayerState = RetrieveMediaPlayerState();

		// Check if the actor is already associated with a media player.
		if (!mediaPlayerState->MediaPlayerExists(actor->mediaPlayerID))
		{
			// Construct a media player from the media.
			std::unique_ptr<MediaPlayer> player = MediaPlayer::Create(mediaPath);

			// Failed to construct media player.
			if (!player) return false;

			// Assign the media player id.
			mediaPlayerID = player->GetID();

			// Add to media player state.
			mediaPlayerState->AddMediaPlayer(std::move(player));

			mediaPlayerState->SetPlayerVolume(mediaPlayerID, actor->volume);
			mediaPlayerState->SetPlaybackOffset(mediaPlayerID, actor->playbackOffset);
			actor->muted ?
				mediaPlayerState->MutePlayer(mediaPlayerID) :
				mediaPlayerState->UnMutePlayer(mediaPlayerID);

		}

		// Setup the gui state.
		SetupActorGuiState(actorID);
		// Reset the timeline gui context.
		SetupTimelineGuiContext();
		// Fix project gui state.
		m_ActorGuiData[0].actorParams.muted = mediaPlayerState->GetAllMuted();

		return true;
	}

	bool AnnotationState::OnActorRemoveCallback(uint32 actorID, uint32 mediaPlayerID)
	{
		// Remove gui state.
		auto it = m_ActorGuiData.find(actorID);
		if (it != m_ActorGuiData.end()) m_ActorGuiData.erase(it);

		// Remove from media player state.
		MediaPlayerState* state = RetrieveMediaPlayerState();
		state->RemoveMediaPlayer(mediaPlayerID);

		// Reset the timeline gui context.
		SetupTimelineGuiContext();
		// Fix project gui state.
		m_ActorGuiData[0].actorParams.muted = state->GetAllMuted();

		return true;
	}

	void AnnotationState::MergeSelectedAnnotations()
	{
		// Retrieve selection from project.
		std::vector<ObjectIdentifier> selection = m_Project->GetSelectedItems();

		// Sort by actor id.
		std::map<uint32, std::vector<ObjectIdentifier>> sortedIdentifiers;
		for (const ObjectIdentifier& id : selection)
		{
			// Insert vector for actor.
			if (sortedIdentifiers.find(id.actorID) == sortedIdentifiers.end())
			{
				sortedIdentifiers[id.actorID] = {};
			}
			// Add id.
			sortedIdentifiers[id.actorID].push_back(id);
		}


		// Retrieve to undo the state until before any merging of annotations.
		uint64 cmndCursor = m_Project->GetCommandCursor();
		m_Project->StartCommandChain();

		// Merge annotations for each of the actors.
		bool anyMerged = false;
		for (const auto& kv : sortedIdentifiers)
		{
			uint64 cmndCursorInner = m_Project->GetCommandCursor();
			m_Project->StartCommandChain();

			ObjectIdentifier merged{ 0, kv.first };
			if (!m_Project->MergeAnnotations(kv.first, kv.second, merged.id))
			{
				m_Project->ClearStateToCursor(cmndCursorInner);
				continue;
			}

			// Select merged annotation.
			m_Project->ToggleSelectItem(merged);
			m_Project->EndCommandChain();

			anyMerged = true;
		}

		m_Project->EndCommandChain();
		if (!anyMerged) m_Project->ClearStateToCursor(cmndCursor);
	}


	void AnnotationState::AddActor()
	{
		// Select the media file for the actor.
		string mediaPath;
		if (!FileDialogUtils::SelectSingleFileDialog(mediaPath, "Audio or video file", FileDialogUtils::GetSupportedMediaExtensions()))
		{
			return;
		}

		// Construct the ActorCreateData.
		ActorCreateData createData;
		createData.label = StringUtils::ExtractFileNameFromUrl(mediaPath);
		createData.mediaPath = mediaPath;
		createData.mediaPlayerID = UINT64_MAX;
		createData.muted = false;
		createData.volume = 1.0f;
		createData.playbackOffset = 0;

		// Add the actor to the project.
		m_Project->AddActor(createData,
			[&](uint32 actorID, string mediaPath, uint32& mediaPlayerID) { return OnActorAddCallback(actorID, mediaPath, mediaPlayerID); },
			[&](uint32 actorID, uint32 mediaPlayerID) { return OnActorRemoveCallback(actorID, mediaPlayerID); });

	}

	void AnnotationState::RemoveActor(uint32 actorID)
	{
		m_Project->RemoveActor(actorID,

			[&](uint32 actorID, string mediaPath, uint32& mediaPlayerID)
			{ return OnActorAddCallback(actorID, mediaPath, mediaPlayerID); },

			[&](uint32 actorID, uint32 mediaPlayerID)
			{ return OnActorRemoveCallback(actorID, mediaPlayerID); });
	}

	MediaPlayerState* AnnotationState::RetrieveMediaPlayerState()
	{
		MediaPlayerState* state =
			OpenComm::StateMachine().FindState<MediaPlayerState>();

		return state;
	}


	void AnnotationState::UnloadProject()
	{
		auto onCancel = []() {};

		auto onContinueNoSave = [&]()
			{
				// Clear all media players.
				MediaPlayerState* mediaPlayerState = OpenComm::StateMachine().FindState<MediaPlayerState>();
				std::vector<uint32> ids(mediaPlayerState->MediaPlayerIDs().begin(), mediaPlayerState->MediaPlayerIDs().end());
				for (const uint32 id : ids)
				{
					mediaPlayerState->RemoveMediaPlayer(id);
				}

				// Swap to default state.
				OpenComm::StateMachine().SwapState<AnnotationState>(std::make_unique<DefaultState>());
			};

		auto onContinueSave = [&]()
			{
				if (m_Project->Save())
				{
					onContinueNoSave();
				}
			};


		// Display a warning before unloading the project.
		// Enable the user to save any unchanged actions.
		if (m_Project->IsDirty())
		{
			UnsavedChangesOverlayStateParams params{};
			params.title = string("Unsaved changes");
			params.text = string("There are unsaved changes in the project. Do you wish to continue?");
			params.onCancel = onCancel;
			params.onContinueSave = onContinueSave;
			params.onContinueDiscard = onContinueNoSave;

			OpenComm::StateMachine().PushState(std::make_unique<UnsavedChangesOverlayState>(params));

			return;
		}

		// Display a pop-up to see if the user **really** wants
		// to unload the project.

		ConfirmationOverlayStateParams params{};
		params.title = string("Unload project");
		params.text = string("Do you really wish to unload the project?");
		params.onCancel = onCancel;
		params.onContinue = onContinueNoSave;

		OpenComm::StateMachine().PushState(std::make_unique<ConfirmationOverlayState>(params));

	}

	void AnnotationState::SetupAddAnnotationState(bool keyframe)
	{
		m_AddAnnotationActive = true;

		ImGuiEx::AddAnnotationLayerParams params;
		params.addKeyframe = keyframe;
		params.onAnnotationAdd = [&](uint32 actorID, int64 start, int64 end)
			{
				OnAnnotationAddCallback(actorID, start, end);
				m_AddAnnotationActive = false;
				m_ClearAddAnnotationLayers = true;
			};
		params.onAbort = [&](uint32 actorID)
			{
				m_AddAnnotationActive = false;
				m_ClearAddAnnotationLayers = true;
			};

		// Add layer for each actor.
		for (ImGuiEx::ActorGuiData& actorgui : MapRange<uint32, ImGuiEx::ActorGuiData>{ &m_ActorGuiData })
		{
			actorgui.layers.push_back
			(
				std::make_unique<ImGuiEx::AddAnnotationLayer>(params)
			);
		}
	}


	void AnnotationState::LabelOverviewGui()
	{
		if (!ImGui::Begin("Labels", &m_DisplayLabelOverviewGui))
		{
			ImGui::End();
			return;
		}

		// Create reorder list.
		if (!ImGuiEx::BeginReorderList("##reorder_label_list"))
		{
			ImGui::End();
			return;
		};

		ImGuiStyle& style = ImGui::GetStyle();

		for (int32 a = 0; a < m_Project->labels().size(); a++)
		{
			const string& label = m_Project->labels()[a];
			uint32 color = m_Project->labelColors().at(label);

			if (!ImGuiEx::BeginReorderItem()) continue;

			ImVec2 avail = ImGui::GetContentRegionAvail();
			ImDrawList* drawlist = ImGui::GetCurrentWindow()->DrawList;

			string renameText = string(ICON_FA_PEN);
			string deleteText = string(ICON_FA_TRASH_CAN);
			string colorText = string(ICON_FA_EYE_DROPPER);

			float32 renameButtonWidth = ImGui::CalcTextSize(renameText.c_str()).x + style.FramePadding.x * 2.0f;
			float32 deleteButtonWidth = ImGui::CalcTextSize(deleteText.c_str()).x + style.FramePadding.x * 2.0f;
			float32 colorButtonWidth = ImGui::CalcTextSize(colorText.c_str()).x + style.FramePadding.x * 2.0f;;
			float32 textWidth = avail.x - renameButtonWidth - deleteButtonWidth - colorButtonWidth - style.ItemSpacing.x * 3.0f;

			// Draw text.
			ImVec2 tpos = ImGui::GetCursorScreenPos();
			ImVec2 tsize = ImVec2(textWidth, avail.y);

			drawlist->AddRectFilled(tpos, tpos + ImVec2(textWidth, avail.y), ImGui::GetColorU32(ImGuiCol_FrameBg), style.FrameRounding);
			drawlist->AddText(tpos, ImGui::GetColorU32(ImGuiCol_Text), label.c_str());

			// Add item to ImGui.
			ImGui::ItemSize(tsize);

			// Color picker.
			ImGui::SameLine(0.0f, style.ItemSpacing.x);
			ImGui::PushStyleColor(ImGuiCol_Button, color);
			if (ImGui::Button(colorText.c_str(), ImVec2(colorButtonWidth, 0.0f)))
			{
				ColorPickerOverlayStateParams params;
				params.title = "Select label color";
				params.color = color;

				params.onContinue = [&](uint32 c)
					{
						// Color did not change.
						if (c == color) return;

						// Change color in project.
						m_Project->ChangeLabelColor(label, c);
					};

				OpenComm::StateMachine().PushState(std::make_unique<ColorPickerOverlayState>(params));

			}
			ImGui::PopStyleColor();

			if (ImGui::IsItemHovered()) ImGui::SetTooltip("Adjust label color.");

			// First item is default label. We cannot delete or rename this label.
			if (a == 0)
			{
				ImGuiEx::EndReorderItem();
				continue;
			}

			// Rename button.
			ImGui::SameLine(0.0f, style.ItemSpacing.x);
			if (ImGui::Button(renameText.c_str(), ImVec2(renameButtonWidth, 0.0f)))
			{
				m_LabelModifyIndex = a;

				TextInputOverlayStateParams params;
				params.inputTextLabel = string("Label ");
				params.text = m_Project->labels()[m_LabelModifyIndex];
				params.maxInputLength = 24;
				params.title = string("Rename label");
				params.onContinue = [&](string text) { m_Project->RenameLabel(m_Project->labels()[m_LabelModifyIndex], text); };
				params.onCancel = [&]() {};

				OpenComm::StateMachine().PushState(std::make_unique<TextInputOverlayState>(params));
			}
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("Rename label.");

			// Delete button.
			ImGui::SameLine(0.0f, style.ItemSpacing.x);
			if (ImGui::Button(deleteText.c_str(), ImVec2(deleteButtonWidth, 0.0f)))
			{
				m_Project->RemoveLabel(label);
			}
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("Delete label.");


			int32 swap = ImGuiEx::EndReorderItem();

			if (swap >= 0)
			{
				m_Project->MoveLabel(a, swap);
				break;
			}
		}


		ImGuiEx::EndReorderList();

		ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));

		if (ImGui::Button(ICON_FA_PLUS " New", ImVec2(-FLT_MIN, 0.0f)))
		{
			TextInputOverlayStateParams params;
			params.inputTextLabel = string("Label ");
			params.text = string();
			params.maxInputLength = 24;
			params.title = string("Add label");
			params.onContinue = [&](string text) { m_Project->AddLabel(text); };
			params.onCancel = [&]() {};

			OpenComm::StateMachine().PushState(std::make_unique<TextInputOverlayState>(params));
		}

		ImGui::End();

	}



	// Project creation functions.

	std::unique_ptr<AnnotationState> AnnotationState::CreateNewProject(string name)
	{
		// Create an empty project.
		std::unique_ptr<OCMProject> project = OCMProject::CreateEmpty(name);

		if (!project) return nullptr;


		// Check if a media player state currently exists. 
		AppStateMachine& stateMachine = OpenComm::StateMachine();
		MediaPlayerState* mediaState = stateMachine.FindState<MediaPlayerState>();

		// Add if media state does not yet exist.
		if (!mediaState) stateMachine.PushState(std::make_unique<MediaPlayerState>());

		// Construct the AnnotationState.
		std::unique_ptr<AnnotationState> annotationState = std::unique_ptr<AnnotationState>(new AnnotationState(std::move(project), true));



		return annotationState;
	}

	std::unique_ptr<AnnotationState> AnnotationState::LoadFromDisk()
	{
		string path;

		if (!FileDialogUtils::SelectSingleFileDialog(path, "Project file", { "*.ocm" }))
		{
			// Return faillure when user did not successfully selected a file. 
			return nullptr;
		}

		// Load a project from disk.
		std::unique_ptr<OCMProject> project = OCMProject::Load(path);

		// Return failure when no project could be created from the selected file.
		if (!project) return nullptr;


		// Setup the media player state.
		if (!SetupMediaPlayerStateOnLoadProject(*project))
		{
			return nullptr;
		}

		return std::unique_ptr<AnnotationState>(new AnnotationState(std::move(project), false));
	}



	// App logic.

	void AnnotationState::OnEnable(void* usrPtr)
	{
		AppState::OnEnable(nullptr);

		// Add dependent states to state machine.
		OpenComm::StateMachine().PushState(std::make_unique<TranscriptionState>(m_Project.get()));
		OpenComm::StateMachine().PushState(std::make_unique<LLMChatState>(m_Project.get()));
	}

	void AnnotationState::OnDisable(void* usrPtr)
	{
		// Remove dependent states to state machine.
		OpenComm::StateMachine().RemoveState<TranscriptionState>();
		OpenComm::StateMachine().RemoveState<LLMChatState>();
	}


	bool AnnotationState::HandleInput(float64 dt)
	{

		using namespace core;

		// Do not process any user interaction 
		// whenever the user is interacting with
		// the GUI.
		if (ImGui::IsAnyItemActive()) return false;

		AppState::HandleInput(dt);

		InputHandler& handler = OpenComm::Window().GetInputHandler();

		bool ctrl = handler.KeyDown(Key::LeftControl) || handler.KeyDown(Key::RightControl);
		bool shft = handler.KeyDown(Key::LeftShift) || handler.KeyDown(Key::RightShift);


		// Undo action.
		if (handler.KeyPressed(Key::Z) && ctrl)
		{
			m_Project->RevertCommand();
		}

		// Redo action.
		if (handler.KeyPressed(Key::Y) && ctrl)
		{
			m_Project->RedoCommand();
		}

		// Focus timeline gui on current presentation time.
		if (handler.KeyPressed(Key::F) && !ctrl)
		{
			ImGuiEx::TimelineGuiLayer::FocusOn(m_TimelineGuiCtx, RetrieveMediaPlayerState()->GetPts());
		}

		// Delete all selected annotations.
		if (handler.KeyPressed(Key::Delete))
		{
			m_Project->DeleteSelectedAnnotations();
		}

		// Deselect all selected annotations.
		if (handler.KeyPressed(Key::Escape))
		{
			m_Project->DeselectAllItems();
		}

		// Set label for selected items.
		if (ctrl)
		{
			auto setLabel = [&](int32 index)
				{
					// Invalid index.
					if (index < 0 || index >= m_Project->labels().size()) return;

					// Check if any selected items.
					if (m_Project->GetSelectedItems().size() == 0) return;

					// Retrieve the label from the project.
					string label = m_Project->labels()[index];

					m_Project->StartCommandChain();

					for (const ObjectIdentifier& identifier : m_Project->SelectedItems())
					{
						m_Project->SetAnnotationLabel(identifier, label);
					}

					m_Project->EndCommandChain();
				};

			if (handler.KeyPressed(Key::Zero)) setLabel(0);
			if (handler.KeyPressed(Key::One)) setLabel(1);
			if (handler.KeyPressed(Key::Two)) setLabel(2);
			if (handler.KeyPressed(Key::Three)) setLabel(3);
			if (handler.KeyPressed(Key::Four)) setLabel(4);
			if (handler.KeyPressed(Key::Five)) setLabel(5);
			if (handler.KeyPressed(Key::Six)) setLabel(6);
			if (handler.KeyPressed(Key::Seven)) setLabel(7);
			if (handler.KeyPressed(Key::Eight)) setLabel(8);
			if (handler.KeyPressed(Key::Nine)) setLabel(9);

		}

		// Arrow-key navigation for annotations.
		if (handler.KeyPressed(Key::Left))
		{
			const std::vector<ObjectIdentifier> selection = m_Project->GetSelectedItems();

			// If no selection, select first annotation in the project.
			if (selection.size() == 0)
			{
				// Find the last annotation
				ObjectIdentifier id;
				if (m_Project->FindLastAnnotation(id))
				{
					// Select annotation.
					m_Project->ToggleSelectItem(id);

					// Focus timeline on annotation.
					const Annotation* annotation = m_Project->FindAnnotation(id);
					const OCMActorData* actor = m_Project->FindActor(id.actorID);
					int64 playbackOffset = actor ? actor->playbackOffset : 0;


					// Retrieve pts. 
					int64 visible = ImGuiEx::TimelineGuiLayer::GetVisibleMilliseconds(m_TimelineGuiCtx);
					int64 pts = annotation->start - playbackOffset + visible * 0.15f;

					ImGuiEx::TimelineGuiLayer::FocusOn(m_TimelineGuiCtx, pts);
					// Seek to start of annotation.
					if (!shft) OnSeekCallback(annotation->start - playbackOffset);
				}
			}
			else
			{
				ObjectIdentifier lastItem{};
				int64 start = INT64_MAX;


				// Find the annotation with the largest "start" in the selection.
				for (const ObjectIdentifier& id : selection)
				{
					// Find annotation.
					const Annotation* annotation = m_Project->FindAnnotation(id);
					if (!annotation) continue;

					// Find the actor for the playback offset.
					const OCMActorData* actor = m_Project->FindActor(id.actorID);
					int64 playbackOffset = actor ? actor->playbackOffset : 0;

					// Check if larger than the last item.
					if (annotation->start - playbackOffset < start)
					{
						start = annotation->start + playbackOffset;
						lastItem = id;
					}
				}

				// Find the next item.
				ObjectIdentifier nextItem;
				if (m_Project->FindPreviousAnnotation(lastItem, nextItem))
				{
					const Annotation* annotation = m_Project->FindAnnotation(nextItem);

					// Deselect all and select the next annotation.
					m_Project->StartCommandChain();
					m_Project->DeselectAllItems();
					m_Project->ToggleSelectItem(nextItem);
					m_Project->EndCommandChain();

					// Focus timeline on annotation.
					const OCMActorData* actor = m_Project->FindActor(nextItem.actorID);
					int64 playbackOffset = actor ? actor->playbackOffset : 0;

					// Retrieve pts. 
					int64 visible = ImGuiEx::TimelineGuiLayer::GetVisibleMilliseconds(m_TimelineGuiCtx);
					int64 pts = annotation->start - playbackOffset + visible * 0.15f;

					ImGuiEx::TimelineGuiLayer::FocusOn(m_TimelineGuiCtx, pts);
					// Seek to start of annotation.
					if (!shft) OnSeekCallback(annotation->start - playbackOffset);
				}
			}
		}
		if (handler.KeyPressed(Key::Right))
		{
			const std::vector<ObjectIdentifier> selection = m_Project->GetSelectedItems();

			// If no selection, select first annotation in the project.
			if (selection.size() == 0)
			{
				// Find the last annotation
				ObjectIdentifier id;
				if (m_Project->FindFirstAnnotation(id))
				{
					// Select annotation.
					m_Project->ToggleSelectItem(id);

					// Focus timeline on annotation.
					const Annotation* annotation = m_Project->FindAnnotation(id);
					const OCMActorData* actor = m_Project->FindActor(id.actorID);
					int64 playbackOffset = actor ? actor->playbackOffset : 0;

					// Retrieve pts.
					int64 visible = ImGuiEx::TimelineGuiLayer::GetVisibleMilliseconds(m_TimelineGuiCtx);
					int64 pts = annotation->start - playbackOffset + visible * 0.15f;

					ImGuiEx::TimelineGuiLayer::FocusOn(m_TimelineGuiCtx, pts);
					// Seek to start of annotation if not holding shift.
					if (!shft) OnSeekCallback(annotation->start - playbackOffset);
				}
			}
			else
			{
				ObjectIdentifier lastItem{};
				int64 start = INT64_MIN;


				// Find the annotation with the lowest "start" in the selection.
				for (const ObjectIdentifier& id : selection)
				{
					// Find annotation.
					const Annotation* annotation = m_Project->FindAnnotation(id);
					if (!annotation) continue;

					// Find the actor for the playback offset.
					const OCMActorData* actor = m_Project->FindActor(id.actorID);
					int64 playbackOffset = actor ? actor->playbackOffset : 0;

					// Check if larger than the last item.
					if (annotation->start - playbackOffset > start)
					{
						start = annotation->start - playbackOffset;
						lastItem = id;
					}
				}

				// Find the next item.
				ObjectIdentifier nextItem;
				if (m_Project->FindNextAnnotation(lastItem, nextItem))
				{
					const Annotation* annotation = m_Project->FindAnnotation(nextItem);

					// Deselect all and select the next annotation.
					m_Project->StartCommandChain();
					m_Project->DeselectAllItems();
					m_Project->ToggleSelectItem(nextItem);
					m_Project->EndCommandChain();

					// Focus timeline on annotation.
					const OCMActorData* actor = m_Project->FindActor(nextItem.actorID);
					int64 playbackOffset = actor ? actor->playbackOffset : 0;

					// Retrieve pts. 
					int64 visible = ImGuiEx::TimelineGuiLayer::GetVisibleMilliseconds(m_TimelineGuiCtx);
					int64 pts = annotation->start - playbackOffset + visible * 0.15f;

					ImGuiEx::TimelineGuiLayer::FocusOn(m_TimelineGuiCtx, pts);
					// Seek to start of annotation.
					if (!shft) OnSeekCallback(annotation->start - playbackOffset);
				}
			}
		}

		return false;
	}

	void AnnotationState::Tick(float64 dt)
	{
		if (m_ClearAddAnnotationLayers)
		{
			m_ClearAddAnnotationLayers = false;
			// Remove the layers from the Gui.
			RemoveLayerFromTimeline<ImGuiEx::AddAnnotationLayer>();
		}

		// Automatically focus on current pts.
		if (m_AutoFocusMedia && !RetrieveMediaPlayerState()->GetPaused())
		{
			using namespace ImGuiEx;

			int64 offset = TimelineGuiLayer::GetPresentatonTimeOffset(m_TimelineGuiCtx);
			int64 visible = TimelineGuiLayer::GetVisibleMilliseconds(m_TimelineGuiCtx);
			int64 pts = m_TimelineGuiCtx.pts;

			// Focus on timeline if pts "runs out of frame".
			if (pts > offset + visible) TimelineGuiLayer::FocusOn(m_TimelineGuiCtx, pts + (visible * 0.35));
		}


		UpdateMediaGuiState();

		// Automatically mute all actors that do not overlap an annotation with pts.
		// Here it becomes messy. We call UpdateMediaGuiState() first since it "fixes"
		// all media state when it does not match the project settings. This is required
		// because the AnnotationState is unaware whenever the OCMProject reverts or 
		// redoes an action. 
		// For auto muting we need to divert from the project state. Therefore we call this
		// after UpdateMediaGuiState(). In the future we handle all logic in UpdateMediaGuiState
		// through callback function for undoing/redoing actions. For now, we require this
		// messy workaround.
		if (m_AutoMuteActors)
		{

			// Go over each of the actors in the project.
			for (const OCMActorData& actor : m_Project->Actors())
			{
				// Check if pts overlaps an actor annotation.
				int64 offset = actor.playbackOffset;
				int64 pts = m_TimelineGuiCtx.pts + offset;

				// Match gui with GetMuted state.
				ImGuiEx::ActorGuiParams& actorGuiData = m_ActorGuiData[actor.actorID].actorParams;
				actorGuiData.muted = true;
				// Mute the media player for the actor by default.
				bool playerMuted;
				RetrieveMediaPlayerState()->GetMuted(actor.mediaPlayerID, playerMuted);

				for (const Annotation& annotation : actor.annotations)
				{
					// Annotation is before pts, try next.
					if (annotation.end < pts) continue;
					// Annotation is past pts, no overlap possible.
					if (annotation.start > pts)
					{
						if (!playerMuted)
						{
							RetrieveMediaPlayerState()->MutePlayer(actor.mediaPlayerID);
						}

						break;
					};

					// Overlap detected. 
					if (playerMuted)
					{
						RetrieveMediaPlayerState()->UnMutePlayer(actor.mediaPlayerID);
					}
					actorGuiData.muted = false;
					break;
				}
			}
		}

	}

	void AnnotationState::Draw(float64 dt)
	{

	}

	void AnnotationState::Gui(float64 dt)
	{
		AppState::Gui(dt);

		// Update annotation gui context.
		MediaPlayerState* state = RetrieveMediaPlayerState();
		m_TimelineGuiCtx.pts = state->GetPts();


		// Display the timeline gui window.
		if (ImGuiEx::BeginAnnotationTimelineGui(m_TimelineGuiCtx))
		{
			for (auto& kv : m_ActorGuiData)
			{
				ImGuiEx::ConstructActorTimelineGui(m_TimelineGuiCtx, kv.second);
			}

			ImGuiEx::EndAnnotationTimelineGui(m_TimelineGuiCtx);
		}


		// Display the overview window for the annotations.
		ImGuiEx::AnnotationOverviewParams annotationOverviewParams;
		annotationOverviewParams.onItemDelete = [&](ObjectIdentifier identifier)
			{
				Annotation dummy;
				m_Project->DeleteAnnotation(identifier, dummy);
			};
		annotationOverviewParams.onItemDescriptionChanged = [&](ObjectIdentifier identifier, string desc)
			{
				m_Project->SetAnnotationDescription(identifier, desc);
			};
		annotationOverviewParams.onItemDeselect = [&](ObjectIdentifier identifier)
			{
				m_Project->ToggleSelectItem(identifier);
			};
		annotationOverviewParams.onItemLabelChanged = [&](ObjectIdentifier identifier, string label)
			{
				m_Project->SetAnnotationLabel(identifier, label);
			};
		CreateAnnotationOverviewGui(annotationOverviewParams, m_TimelineGuiCtx, *m_Project);


		// Display the overview window for the labels.
		if (m_DisplayLabelOverviewGui) LabelOverviewGui();

	}

}; // End of namespace app.