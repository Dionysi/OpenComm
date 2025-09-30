#include "AnnotationState.h"

#include "OpenComm.h"
#include "MediaPlayerState.h"

#include "app/app_states/AppStateMachine.h"

#include "app/utilities/FileDialogUtils.h"
#include "app/utilities/StringUtils.h"
#include "app/utilities/IteratorUtils.h"
#include "app/utilities/PTSFormatUtils.h"

#include "app/gui/annotation/overview/AnnotationOverviewGui.h"
#include "app/gui/annotation/overview/LabelOverviewGui.h"

#include "core/error/FatalError.h"
#include "core/debug/Log.h"

#include <IconFontCppHeaders/IconsFontAwesome7.h>
#include <iostream>

#include "DefaultState.h"
#include "overlays/UnsavedChangesOverlayState.h"
#include "overlays/ConfirmationOverlayState.h"
#include "overlays/DropdownOverlayState.h"
#include "overlays/TextInputOverlayState.h"

namespace app
{

	bool AnnotationState::SetupMediaPlayerStateOnLoadProject(OCMProject& project)
	{
		// Try to fetch the media player state from the state machine.
		MediaPlayerState* mps = RetrieveMediaPlayerState();

		if (mps)
		{
			OpenComm::GetStateMachine().SwapState<MediaPlayerState>(nullptr);
		}

		// Add media player state to state machine.
		OpenComm::GetStateMachine().PushState(std::make_unique<MediaPlayerState>());
		mps = RetrieveMediaPlayerState();

		// Set the general properties for the project.
		mps->SetMasterVolume(project.masterVolume());

		// Go over each actor in the project. 
		for (OCMActorData& actor : project.Actors())
		{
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
			actor.mediaPlayerID = player->id();

			// Set properties for media player.
			player->SetVolume(actor.volume, project.masterVolume());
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

		// Add actor.
		MenuItem addActorItem{};
		addActorItem.label = string(ICON_FA_PERSON_CIRCLE_PLUS) + string(" Add actor");
		addActorItem.enabled = &s_MenuItemEnabled;
		addActorItem.selected = nullptr;
		addActorItem.onClick = [&]() { AddActor(); };
		addActorItem.shortcut = {};
		AddMenuItem(m_ProjectGroupLabel, addActorItem);


		// Remove actor.
		MenuItem removeActorItem{};
		removeActorItem.label = string(ICON_FA_PERSON_CIRCLE_MINUS) + string(" Remove actor");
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

				OpenComm::GetStateMachine().PushState(std::make_unique<DropdownOverlayState>(params));
			};

		removeActorItem.shortcut = {};
		AddMenuItem(m_ProjectGroupLabel, removeActorItem);


		// View label overview.
		MenuItem labelOverviewItem{};
		labelOverviewItem.label = string(ICON_FA_TAG) + string(" View labels");
		labelOverviewItem.enabled = &s_MenuItemEnabled;
		labelOverviewItem.selected = &m_DisplayLabelOverviewGui;
		labelOverviewItem.onClick = [&]() {};
		labelOverviewItem.shortcut = {};
		AddMenuItem(m_ViewGroupLabel, labelOverviewItem);


		// Save project.
		MenuItem saveProjectItem{};
		saveProjectItem.label = string(ICON_FA_FLOPPY_DISK) + string(" Save");
		saveProjectItem.enabled = &s_MenuItemEnabled;
		saveProjectItem.selected = nullptr;
		saveProjectItem.onClick = [&]() { m_Project->Save(); };
		saveProjectItem.shortcut = { { core::Key::LeftControl, core::KeyState::Down }, { core::Key::S, core::KeyState::Pressed } };
		AddMenuItem(m_FileGroupLabel, saveProjectItem);


		// Save project as.
		MenuItem saveProjectAsItem{};
		saveProjectItem.label = string(ICON_FA_FLOPPY_DISK) + string(" Save as");
		saveProjectItem.enabled = &s_MenuItemEnabled;
		saveProjectItem.selected = nullptr;
		saveProjectItem.onClick = [&]() { m_Project->SaveAs(); };
		saveProjectItem.shortcut = { { core::Key::LeftShift, core::KeyState::Down }, { core::Key::LeftControl, core::KeyState::Down }, { core::Key::S, core::KeyState::Pressed } };
		AddMenuItem(m_FileGroupLabel, saveProjectItem);


		// Unload project.
		MenuItem unloadProjectItem{};
		unloadProjectItem.label = string(ICON_FA_RIGHT_FROM_BRACKET) + string(" Unload project");
		unloadProjectItem.enabled = &s_MenuItemEnabled;
		unloadProjectItem.selected = nullptr;
		unloadProjectItem.onClick = [&]() { UnloadProject(); };
		unloadProjectItem.shortcut = {};
		AddMenuItem(m_FileGroupLabel, unloadProjectItem);


		// Add annotation.
		MenuItem addKeyframeAnnotationItem{};
		unloadProjectItem.label = string(ICON_FA_DIAMOND) + string(" Add keyframe");
		unloadProjectItem.enabled = &s_MenuItemEnabled;
		unloadProjectItem.selected = nullptr;
		unloadProjectItem.onClick = [&]() { SetupAddAnnotationState(true); };
		unloadProjectItem.shortcut =
		{
			core::KeyStroke
			{
				core::Key::LeftControl,
				core::KeyState::Down
			},
			core::KeyStroke
			{
				core::Key::K,
				core::KeyState::Pressed
			}
		};
		AddMenuItem(m_ProjectGroupLabel, unloadProjectItem);

		MenuItem addTimespanAnnotationItem{};
		addTimespanAnnotationItem.label = string(ICON_FA_ARROWS_LEFT_RIGHT_TO_LINE) + string(" Add timespan");
		addTimespanAnnotationItem.enabled = &s_MenuItemEnabled;
		addTimespanAnnotationItem.selected = nullptr;
		addTimespanAnnotationItem.onClick = [&]() { SetupAddAnnotationState(false); };
		addTimespanAnnotationItem.shortcut =
		{
			core::KeyStroke
			{
				core::Key::LeftControl,
				core::KeyState::Down
			},
			core::KeyStroke
			{
				core::Key::T,
				core::KeyState::Pressed
			}
		};
		AddMenuItem(m_ProjectGroupLabel, addTimespanAnnotationItem);
	}

	void AnnotationState::CreateActorsFromMedia()
	{
		MediaPlayerState* mediaState = RetrieveMediaPlayerState();
		std::vector<uint32> mediaPlayerIDs;

		// Construct an actor for each of the media players currently active.
		for (const MediaPlayer& player : mediaState->MediaPlayers())
		{

			ActorCreateData createData;
			createData.label = StringUtils::ExtractFileNameFromUrl(player.mediaPath());
			createData.playbackOffset = player.playbackOffset();
			createData.mediaPath = player.mediaPath();
			createData.mediaPlayerID = player.id();
			createData.volume = player.volume();
			createData.muted = player.muted();

			// Add the actor to the project.
			if (m_Project->AddActor(createData,
				[&](uint32 actorID, string mediaPath, uint32& mediaPlayerID) { return OnActorAddCallback(actorID, mediaPath, mediaPlayerID); },
				[&](uint32 actorID, uint32 mediaPlayerID) { return OnActorRemoveCallback(actorID, mediaPlayerID); }))
			{
				// Successfully added actor to the project. 
				continue;
			}

			// Failed to add actor to the project. Add media player id to be removed from the project later on.
			mediaPlayerIDs.push_back(player.id());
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
		m_TimelineGuiCtx.minPts = state->minPts();
		m_TimelineGuiCtx.maxPts = state->maxPts();
	}


	void AnnotationState::SetupActorGuiState(uint32 actorID)
	{
		// Check if gui data exists for the actor.
		if (m_ActorGuiData.find(actorID) != m_ActorGuiData.end())
		{
			m_ActorGuiData.erase(m_ActorGuiData.find(actorID));
		}


		// Retrieve the media player id for the actor.
		const OCMActorData* actorData = m_Project->FindActor(actorID);
		uint32 playerID = actorData->mediaPlayerID;
		MediaPlayerState* state = RetrieveMediaPlayerState();


		// Setup the gui data.
		ImGuiEx::ActorGuiData guiData{};

		guiData.actorParams.actorID = actorID;
		guiData.actorParams.hasVideo = state->IsVideoPlayer(playerID);
		guiData.actorParams.label = actorData->label;
		guiData.actorParams.minVolume = 0.0f;
		guiData.actorParams.maxVolume = 4.0f;
		state->muted(playerID, guiData.actorParams.muted);
		state->playbackOffset(playerID, guiData.actorParams.playbackOffset);
		guiData.actorParams.showThumbnails = false;
		guiData.actorParams.showVideoPlayer = state->IsVideoPlayer(playerID);
		state->volume(playerID, guiData.actorParams.volume);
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
		
		auto thmbLayer = SetupActorThumbnailLayer(actorID);
		if (thmbLayer) guiData.layers.push_back(std::move(thmbLayer));

		guiData.layers.push_back(SetupActorScrubberLayer(actorID));
		guiData.layers.push_back(SetupActorAnnotationLayer(actorID));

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
		state->duration(playerID, duration);

		AudioData audioData;
		state->GetAudioData(playerID, audioData);


		ImGuiEx::AudioWaveLayerData data =
			ImGuiEx::AudioWaveLayer::ExtractWaveLayerData(audioData, 1000);


		return std::make_unique<ImGuiEx::AudioWaveLayer>(data, duration, &m_ActorGuiData[actorID].actorParams.volume);
	}

	std::unique_ptr<ImGuiEx::ThumbnailLayer> AnnotationState::SetupActorThumbnailLayer(uint32 actorID)
	{

		MediaPlayerState* state = RetrieveMediaPlayerState();
		uint32 playerID = m_Project->FindActor(actorID)->mediaPlayerID;

		// Media player is not a video player.
		if (!state->IsVideoPlayer(playerID)) return nullptr;

		// Retrieve media duration.
		int64 duration;
		state->duration(playerID, duration);

		// Extract the thumbnails for the video player.
		VideoPlayerData videoData;
		state->GetVideoPlayerData(playerID, videoData);

		// Compute thumbnail size.
		uint32 width = uint32((float32)videoData.frameWidth * (ImGuiEx::GetActorTimelineGuiHeight() / (float32)videoData.frameHeight));
		uint32 height = ImGuiEx::GetActorTimelineGuiHeight();

		// Extract a maximum of 192 thumbnails.
		constexpr uint64 maxThumbnails = 96;
		uint64 interval = std::max(1000llu, (uint64)duration / maxThumbnails);
		std::vector<Thumbnail> thumbnails = state->ExtractThumbnails(playerID, width, height, interval);

		// Failed to extract thumbnails.
		if (thumbnails.size() == 0) return nullptr;

		ImGuiEx::ThumbnailLayerData thumbnailLayerData;
		thumbnailLayerData.width = width;
		thumbnailLayerData.height = height;
		thumbnailLayerData.interval = interval;
		thumbnailLayerData.thumbnails = thumbnails;


		return std::make_unique<ImGuiEx::ThumbnailLayer>(thumbnailLayerData, duration);
	}

	std::unique_ptr<ImGuiEx::AnnotationOverlayLayer> AnnotationState::SetupActorAnnotationLayer(uint32 actorID)
	{
		ImGuiEx::AnnotationOverlayLayerParams params{};
		params.annotations = &m_Project->FindActor(actorID)->annotations;
		params.selected = &m_Project->selectedItems();
		params.onAnnotationChange = [&](ObjectIdentifier id, int64 a, int64 b) { OnAnnotationChangeCallback(id, a, b); };
		params.onAnnotationChangeEnd = [&](ObjectIdentifier id, int64 a, int64 b) { OnAnnotationChangeEndCallback(id, a, b); };
		params.onSelect = [&](ObjectIdentifier id) { OnToggleSelectedCallback(id); };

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
		guiData.actorParams.hasVideo = false;
		guiData.actorParams.label = m_Project->projectName();
		guiData.actorParams.minVolume = 0.0f;
		guiData.actorParams.maxVolume = 4.0f;
		guiData.actorParams.muted = state->allMuted();
		guiData.actorParams.playbackOffset = 0;
		guiData.actorParams.showThumbnails = false;
		guiData.actorParams.showVideoPlayer = false;
		guiData.actorParams.volume = state->masterVolume();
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
		params.selected = &m_Project->selectedItems();
		params.onAnnotationChange = [&](ObjectIdentifier id, int64 a, int64 b) { OnAnnotationChangeCallback(id, a, b); };
		params.onAnnotationChangeEnd = [&](ObjectIdentifier id, int64 a, int64 b) { OnAnnotationChangeEndCallback(id, a, b); };
		params.onSelect = [&](ObjectIdentifier id) { OnToggleSelectedCallback(id); };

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
			mediaPlayerState->volume(playerID, volume);
			if (volume != actorProjectData.volume)
			{
				mediaPlayerState->SetPlayerVolume(playerID, actorProjectData.volume);
			}

			bool muted;
			mediaPlayerState->muted(playerID, muted);
			if (muted != actorProjectData.muted)
			{
				actorProjectData.muted ? mediaPlayerState->MutePlayer(playerID) :
					mediaPlayerState->UnMutePlayer(playerID);
			}

			int64 playbackOffset;
			mediaPlayerState->playbackOffset(playerID, playbackOffset);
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

		for (const MediaPlayer& player : mediaPlayerState->MediaPlayers())
		{
			if (!player.muted())
			{
				projectGuiData.muted = false;
				break;
			}
		}

		// Update master volume.
		if (m_Project->masterVolume() != mediaPlayerState->masterVolume())
		{
			mediaPlayerState->SetMasterVolume(m_Project->masterVolume());
		}

		SetupTimelineGuiContext();

	}



	// GUI callback functions.

	void AnnotationState::OnToggleMuteCallback(uint32 actorID)
	{
		// Only toggle the muted state here. 
		// In the future, we use this function as a callback
		// for the ToggleMuteCommand::Apply and ToggleMuteCommand::Revert
		// callback functions.
		if (!m_Project->ToggleMute(actorID)) return;

		// Update the media player accordingly.
		MediaPlayerState* state = RetrieveMediaPlayerState();
		const OCMActorData* actor = m_Project->FindActor(actorID);
		uint32 playerID = actor->mediaPlayerID;

		actor->muted ? state->MutePlayer(playerID) : state->UnMutePlayer(playerID);

		//// Retrieve the media player id for the actor.
		//const OCMActorData* actorData = m_Project->FindActor(actorID);
		//uint32 playerID = actorData->mediaPlayerID;

		//MediaPlayerState* state = RetrieveMediaPlayerState();

		//bool muted;
		//if (!state->muted(playerID, muted))
		//{
		//	core::Debug::Log("OnToggleMuteCallback::MediaPlayerID does exist.\nActor id: %u, Media player id: %u", actorID, playerID);
		//	return;
		//}

		//// Mute/unmute accordingly.
		//muted ? state->UnMutePlayer(playerID) : state->MutePlayer(playerID);

		//// Update the gui params.
		//m_ActorGuiData[actorID].actorParams.muted = !muted;
		//m_ActorGuiData[0].actorParams.muted = state->allMuted();
	}

	void AnnotationState::OnToggleMuteOthersCallback(uint32 actorID)
	{
		bool unmuteOthers = true;

		// Check if ANY media player is currently not muted.
		for (const OCMActorData& actor : m_Project->Actors())
		{
			// Skip current actor.
			if (actor.actorID == actorID) continue;

			// Check if any other actor is not muted.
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

			// Check if any other actor is not muted.
			if (actor.muted != unmuteOthers) continue;

			// Mute the actor when unmuted.
			if (m_Project->ToggleMute(actor.actorID))
			{
				state->MutePlayer(actor.actorID);
			}
		}

		// Unmute the current actor.
		if (m_Project->FindActor(actorID)->muted)
		{
			if (m_Project->ToggleMute(actorID))
			{
				state->UnMutePlayer(actorID);
			}
		}

		m_Project->EndCommandChain();


		//// Retrieve the media player id for the actor.
		//const OCMActorData* actorData = m_Project->FindActor(actorID);
		//uint32 playerID = actorData->mediaPlayerID;

		//MediaPlayerState* state = RetrieveMediaPlayerState();


		//// After calling this function, there is always at least one media player that is not muted.
		//m_ActorGuiData[0].actorParams.muted = false;

		//for (const uint32& pid : state->MediaPlayerIDs())
		//{
		//	// Skip the actor's media player.
		//	if (pid == playerID) continue;

		//	bool muted;
		//	state->muted(pid, muted);

		//	// If *any* other media player is not muted, we mute all the other 
		//	// players and unmute the actor's player.
		//	if (!muted)
		//	{
		//		state->MuteAll();
		//		state->UnMutePlayer(playerID);

		//		// Update the actor gui params.
		//		for (auto& kv : m_ActorGuiData)
		//		{
		//			// Do not mute the project state.
		//			if (kv.first == 0) continue;

		//			kv.second.actorParams.muted = true;
		//		}

		//		m_ActorGuiData[actorID].actorParams.muted = false;


		//		return;
		//	}
		//}

		//// Update the actor gui params.
		//for (auto& kv : m_ActorGuiData) kv.second.actorParams.muted = false;


		//// All media players were muted. Unmute them all.
		//state->UnMuteAll();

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
		m_Project->StartMock();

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
				m_Project->ClearMock();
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
		// Clear previous volume change changes.
		m_Project->ClearMock();


		m_Project->StartMock();
		m_Project->StartCommandChain();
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
				m_Project->ClearMock();
				return;
			}

			if (actor->muted)
			{
				m_Project->ToggleMute(actorID);
			}
		}

		if (!m_Project->ChangeVolume(actorID, volume))
		{
			m_Project->ClearMock();
			return;
		}

		m_Project->EndCommandChain();
		m_Project->CommitMock();
	}


	int64 AnnotationState::OnPlaybackOffsetChangeCallback(uint32 actorID, int64 delta)
	{
		// Pause the media whenever the user changed the callback.
		MediaPlayerState* state = RetrieveMediaPlayerState();
		state->Pause();

		// Retrieve the actor from the project.
		const OCMActorData* actor = m_Project->FindActor(actorID);
		int64 playbackOffset = actor->playbackOffset + delta;

		m_Project->StartMock();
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

		m_Project->ClearMock();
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

		OpenComm::GetStateMachine().PushState(std::make_unique<TextInputOverlayState>(params));
	}


	void AnnotationState::OnToggleMuteAllCallback()
	{
		bool allMuted = true;
		// Check if ANY media player is currently not muted.
		for (const OCMActorData& actor : m_Project->Actors())
		{
			// Check if any other actor is not muted.
			if (actor.muted) continue;

			allMuted = false;
			break;
		}


		MediaPlayerState* state = RetrieveMediaPlayerState();

		// Start command chain for undoing/redoing multiple commands at once.
		m_Project->StartCommandChain();
		for (const OCMActorData& actor : m_Project->Actors())
		{

			// Check if any other actor is not muted.
			if (actor.muted != allMuted) continue;

			// Mute the actor when unmuted.
			if (m_Project->ToggleMute(actor.actorID))
			{
				state->MutePlayer(actor.actorID);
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
		m_Project->StartMock();
		m_Project->AdjustAnnotationStartEnd(identifier, start, end);
	}

	void AnnotationState::OnAnnotationChangeEndCallback(ObjectIdentifier identifier, int64 start, int64 end)
	{
		// Clear all previous mock changes for single undo/redo.
		m_Project->ClearMock();
		m_Project->AdjustAnnotationStartEnd(identifier, start, end);
	}


	void AnnotationState::OnToggleSelectedCallback(ObjectIdentifier identifier)
	{
		core::InputHandler& handler = OpenComm::GetWindow().GetInputHandler();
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

	void AnnotationState::OnAnnotationAddCallback(uint32 actorID, int64 start, int64 end)
	{
		// Add annotation to project.
		uint32 dummy;
		m_Project->AddAnnotation(actorID, { 0, start, end }, dummy);
		m_ClearAddAnnotationLayers = true;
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
			mediaPlayerID = player->id();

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
		m_ActorGuiData[0].actorParams.muted = mediaPlayerState->allMuted();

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
		m_ActorGuiData[0].actorParams.muted = state->allMuted();

		return true;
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
			OpenComm::GetStateMachine().FindState<MediaPlayerState>();

		return state;
	}


	void AnnotationState::UnloadProject()
	{
		auto onCancel = []() {};

		auto onContinueNoSave = [&]()
			{
				OpenComm::GetStateMachine().SwapState<AnnotationState>(std::make_unique<DefaultState>());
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

			OpenComm::GetStateMachine().PushState(std::make_unique<UnsavedChangesOverlayState>(params));

			return;
		}

		// Display a pop-up to see if the user **really** wants
		// to unload the project.

		ConfirmationOverlayStateParams params{};
		params.title = string("Unload project");
		params.text = string("Do you really wish to unload the project?");
		params.onCancel = onCancel;
		params.onContinue = onContinueNoSave;

		OpenComm::GetStateMachine().PushState(std::make_unique<ConfirmationOverlayState>(params));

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



	// Project creation functions.

	std::unique_ptr<AnnotationState> AnnotationState::CreateNewProject(string name)
	{
		// Create an empty project.
		std::unique_ptr<OCMProject> project = OCMProject::CreateEmpty(name);

		if (!project) return nullptr;


		// Check if a media player state currently exists. 
		AppStateMachine& stateMachine = OpenComm::GetStateMachine();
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
	}

	void AnnotationState::OnDisable(void* usrPtr)
	{

	}


	bool AnnotationState::HandleInput(float64 dt)
	{
		using namespace core;

		// Do not process any user interaction 
		// whenever the user is interacting with
		// the GUI.
		if (ImGui::IsAnyItemActive()) return false;

		AppState::HandleInput(dt);

		InputHandler& handler = OpenComm::GetWindow().GetInputHandler();

		bool ctrl = handler.KeyDown(Key::LeftControl) || handler.KeyDown(Key::RightControl);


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
		if (handler.KeyPressed(Key::F))
		{
			ImGuiEx::TimelineGuiLayer::FocusOn(m_TimelineGuiCtx, RetrieveMediaPlayerState()->pts());
		}

		// Delete all selected annotations.
		if (handler.KeyPressed(Key::Delete))
		{
			m_Project->DeleteSelectedAnnotations();
		}

		// Deselect all selected annotations.
		if (handler.KeyPressed(Key::D) && ctrl)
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
					if (m_Project->selectedItems().size() == 0) return;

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

		return false;
	}

	void AnnotationState::Tick(float64 dt)
	{
		if (m_ClearAddAnnotationLayers)
		{
			m_ClearAddAnnotationLayers = false;
			// Remove the layers from the Gui.
			RemoveLayerFromGui<ImGuiEx::AddAnnotationLayer>();
		}

		UpdateMediaGuiState();
	}

	void AnnotationState::Draw(float64 dt)
	{

	}

	void AnnotationState::Gui(float64 dt)
	{
		AppState::Gui(dt);

		// Update annotation gui context.
		MediaPlayerState* state = RetrieveMediaPlayerState();
		m_TimelineGuiCtx.pts = state->pts();


		// Display the timeline gui window.
		if (BeginAnnotationTimelineGui(m_TimelineGuiCtx))
		{
			for (auto& kv : m_ActorGuiData)
			{
				// Enable/disable all layers according to the actor params.
				uint32 actorID = kv.first;
				ImGuiEx::ActorGuiParams& params = kv.second.actorParams;

				std::vector<std::unique_ptr<ImGuiEx::TimelineGuiLayer>>& layers = kv.second.layers;

				for (std::unique_ptr<ImGuiEx::TimelineGuiLayer>& layer : layers)
				{
					ImGuiEx::ThumbnailLayer* thmbLayer = dynamic_cast<ImGuiEx::ThumbnailLayer*>(layer.get());
					ImGuiEx::AudioWaveLayer* waveLayer = dynamic_cast<ImGuiEx::AudioWaveLayer*>(layer.get());

					if (thmbLayer)
					{
						thmbLayer->active = params.showThumbnails;
					}
					else if (waveLayer)
					{
						waveLayer->active = !params.showThumbnails;
					}


				}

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
		if (m_DisplayLabelOverviewGui)
		{

			ImGuiEx::LabelOverviewGuiParams labelOverviewParams;
			labelOverviewParams.displayWindow = &m_DisplayLabelOverviewGui;

			labelOverviewParams.onItemMove = [&](int32 a, int32 b) { m_Project->MoveLabel(a, b); };
			labelOverviewParams.onItemDelete = [&](int32 a) { m_Project->RemoveLabel(m_Project->labels()[a]); };

			// Add overlay for adding new label.
			labelOverviewParams.onItemAdd = [&]()
				{
					TextInputOverlayStateParams params;
					params.inputTextLabel = string("Label ");
					params.text = string();
					params.maxInputLength = 24;
					params.title = string("Add label");
					params.onContinue = [&](string text) { m_Project->AddLabel(text); };
					params.onCancel = [&]() {};

					OpenComm::GetStateMachine().PushState(std::make_unique<TextInputOverlayState>(params));
				};

			// Add overlay for changing label text.
			labelOverviewParams.onItemModify = [&](int32 a)
				{
					m_LabelModifyIndex = a;

					TextInputOverlayStateParams params;
					params.inputTextLabel = string("Label ");
					params.text = m_Project->labels()[m_LabelModifyIndex];
					params.maxInputLength = 24;
					params.title = string("Change label");
					params.onContinue = [&](string text) { m_Project->RenameLabel(m_Project->labels()[m_LabelModifyIndex], text); };
					params.onCancel = [&]() {};

					OpenComm::GetStateMachine().PushState(std::make_unique<TextInputOverlayState>(params));
				};

			ImGuiEx::CreateLabelOverviewGui(m_Project->labels(), labelOverviewParams);
		}

	}

}; // End of namespace app.