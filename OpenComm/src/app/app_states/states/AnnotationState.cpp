#include "AnnotationState.h"

#include "OpenComm.h"

#include "MediaPlayerState.h"
#include "app/app_states/AppStateMachine.h"

#include "app/utilities/FileDialogUtils.h"
#include "app/utilities/StringUtils.h"
#include "app/utilities/IteratorUtils.h"

#include "app/gui/annotation/overview/AnnotationOverviewGui.h"
#include "app/gui/annotation/overview/LabelOverviewGui.h"

#include "app/gui/overlays/TextInputOverlay.h"
#include "app/gui/overlays/DropdownOverlay.h"

#include <IconFontCppHeaders/IconsFontAwesome7.h>
#include <core/debug/Log.h>
#include <iostream>


namespace app
{

	bool AnnotationState::SetupMediaPlayerStateOnLoadProject(OCMProject& project)
	{
		// Try to fetch the media player state from the state machine.
		MediaPlayerState* mps = OpenComm::GetStateMachine().FindState<MediaPlayerState>();

		// Media player state not found. Add to state machine.
		if (!mps)
		{
			// Add media player state to state machine.
			OpenComm::GetStateMachine().PushState(std::make_unique<MediaPlayerState>());
			mps = OpenComm::GetStateMachine().FindState<MediaPlayerState>();
		}

		// Check if a media player exists for each of the actors in the project.
		for (OCMActorData& actor : project.Actors())
		{

			// If a media player exists for the actor, we do not have to do anything.
			if (mps->MediaPlayerExists(actor.mediaPlayerID))
			{
				continue;
			}

			// Try to load the media player from the path.
			std::unique_ptr<MediaPlayer> mediaPlayer = MediaPlayer::Create(actor.mediaPath);

			// Add media player to playing state if it exists.
			if (mediaPlayer)
			{
				mps->AddMediaPlayer(std::move(mediaPlayer));
				continue;
			}

			// Prompt the user to select a player from disk.
			string mediaPath;
			if (FileDialogUtils::SelectSingleFileDialog(mediaPath, "Media file", FileDialogUtils::GetSupportedMediaExtensions()))
			{
				// Load the media player from path.
				std::unique_ptr<MediaPlayer> mediaPlayer = MediaPlayer::Create(mediaPath);

				// Add media player to playing state if it exists.
				// TODO: if the tool fails to load a media player,
				// for example because the video has no audio stream,
				// we should provide the user with a pop-up stating
				// the error, providing another chance to load a
				// different media file.
				if (mediaPlayer)
				{
					actor.mediaPath = mediaPath;
					actor.mediaPlayerID = mediaPlayer->id();
					//actor.label = actor.label.empty() ?
					//	actor.label = StringUtils::ExtractFileNameFromUrl(mediaPath) :
					//	actor.label;


					mps->AddMediaPlayer(std::move(mediaPlayer));
					continue;
				}
			}

			// Failed to retrieve a media player path.
			return false;
		}

		// Remove any media players for which there is no Actor in the project.
		std::vector<uint32> idsToRemove{};

		for (const uint32& id : mps->MediaPlayerIDs())
		{
			bool idFound = false;
			// Check if actor does not exists in project.
			for (const OCMActorData& actor : project.Actors())
			{
				// ID found.
				if (actor.mediaPlayerID == id)
				{
					idFound = true;
					break;
				}
			}

			if (!idFound)
			{
				idsToRemove.push_back(id);
			}
		}

		// Remove all media players that do not correspond to an actor.
		for (const uint32& id : idsToRemove)
		{
			mps->RemoveMediaPlayer(id);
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
		removeActorItem.onClick = [&]() { m_DisplayRemoveActorOverlay = true; };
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

	}

	void AnnotationState::CreateActorsFromMedia()
	{
		MediaPlayerState* mediaState = OpenComm::GetStateMachine().FindState<MediaPlayerState>();
		std::vector<uint32> mediaPlayerIDs;

		// Construct an actor for each of the media players currently active.
		for (const MediaPlayer& player : mediaState->MediaPlayers())
		{

			ActorCreateData createData;
			createData.label = StringUtils::ExtractFileNameFromUrl(player.GetMetaData().path);
			createData.mediaPath = player.GetMetaData().path;
			createData.mediaPlayerID = player.id();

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
		// Setup the gui context.
		m_TimelineGuiCtx.minPts = 0;
		m_TimelineGuiCtx.maxPts = 0;

		// State should always exist since the CreateXXX functions always call SetupMediaPlayerState(...). 
		MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();
		m_TimelineGuiCtx.masterVolume = state->masterVolume();

		for (MediaPlayer& mp : state->MediaPlayers())
		{
			m_TimelineGuiCtx.maxPts = glm::max(m_TimelineGuiCtx.maxPts, mp.GetMetaData().duration - mp.GetMetaData().playbackOffset);
		}
	}

	void AnnotationState::SetupActorGuiState(uint32 actorID)
	{
		// Check if gui data exists for the actor.
		if (m_ActorGuiData.find(actorID) != m_ActorGuiData.end())
		{
			m_ActorGuiData.erase(m_ActorGuiData.find(actorID));
		}


		// Retrieve the media player id for the actor.
		const OCMActorData* actorData = m_Project->GetActor(actorID);
		uint32 playerID = actorData->mediaPlayerID;
		MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();


		// Setup the gui data.
		ImGuiEx::ActorGuiData guiData{};

		guiData.actorParams.actorID = actorID;
		guiData.actorParams.hasVideo = state->IsVideoPlayer(playerID);
		guiData.actorParams.label = actorData->label;
		guiData.actorParams.minVolume = 0.0f;
		guiData.actorParams.maxVolume = 4.0f;
		state->muted(playerID, guiData.actorParams.muted);
		state->playbackOffset(playerID, guiData.actorParams.offset);
		guiData.actorParams.showThumbnails = false;
		guiData.actorParams.showVideoPlayer = state->IsVideoPlayer(playerID);
		state->volume(playerID, guiData.actorParams.volume);

		guiData.actorParams.onToggleMute = [&](uint32 actorID) { OnToggleMuteCallback(actorID); };
		guiData.actorParams.onToggleMuteOthers = [&](uint32 actorID) { OnToggleMuteOthersCallback(actorID); };
		guiData.actorParams.onToggleThumbnails = [&](uint32 actorID) { OnToggleThumbnailsCallback(actorID); };
		guiData.actorParams.onToggleVideoPlayer = [&](uint32 actorID) { OnToggleVideoPlayerCallback(actorID); };
		guiData.actorParams.onVolumeChange = [&](uint32 actorID, float32 volume) { OnVolumeChangeCalback(actorID, volume); };
		guiData.actorParams.onLabelChangePressed = [&](uint32 actorID) { OnActorLabelChangeCallback(actorID); };

		// Setup the actor gui layers.
		guiData.layers.push_back(SetupActorScrubberLayer(actorID));
		guiData.layers.push_back(SetupActorAudioWaveLayer(actorID));
		guiData.layers.push_back(SetupActorThumbnailLayer(actorID));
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
		MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();
		uint32 playerID = m_Project->GetActor(actorID)->mediaPlayerID;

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

		MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();
		uint32 playerID = m_Project->GetActor(actorID)->mediaPlayerID;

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
		constexpr uint64 maxThumbnails = 192;
		uint64 interval = glm::max(1000llu, (uint64)duration / maxThumbnails);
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
		params.annotations = &m_Project->GetActor(actorID)->annotations;
		params.selected = &m_Project->GetSelectedItems();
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

		MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();


		// Setup the gui data.
		ImGuiEx::ActorGuiData guiData{};

		guiData.actorParams.actorID = 0;
		guiData.actorParams.hasVideo = false;
		guiData.actorParams.label = m_Project->ProjectName();
		guiData.actorParams.minVolume = 0.0f;
		guiData.actorParams.maxVolume = 4.0f;
		guiData.actorParams.muted = state->allMuted();
		guiData.actorParams.offset = 0;
		guiData.actorParams.showThumbnails = false;
		guiData.actorParams.showVideoPlayer = false;
		guiData.actorParams.volume = state->masterVolume();

		guiData.actorParams.onToggleMute = [&](uint32 actorID) { OnToggleMuteAllCallback(); };
		guiData.actorParams.onToggleMuteOthers = [&](uint32 actorID) { OnToggleMuteAllCallback(); };
		guiData.actorParams.onToggleThumbnails = [&](uint32 actorID) {};
		guiData.actorParams.onToggleVideoPlayer = [&](uint32 actorID) {};
		guiData.actorParams.onVolumeChange = [&](uint32 actorID, float32 volume) { OnVolumeChangeCalback(actorID, volume); };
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
		params.annotations = &m_Project->GetProjectAnnotations();
		params.selected = &m_Project->GetSelectedItems();
		params.onAnnotationChange = [&](ObjectIdentifier id, int64 a, int64 b) { OnAnnotationChangeCallback(id, a, b); };
		params.onAnnotationChangeEnd = [&](ObjectIdentifier id, int64 a, int64 b) { OnAnnotationChangeEndCallback(id, a, b); };
		params.onSelect = [&](ObjectIdentifier id) { OnToggleSelectedCallback(id); };

		return std::make_unique<ImGuiEx::AnnotationOverlayLayer>(params);
	}


	// GUI callback functions.

	void AnnotationState::OnToggleMuteCallback(uint32 actorID)
	{
		// Retrieve the media player id for the actor.
		const OCMActorData* actorData = m_Project->GetActor(actorID);
		uint32 playerID = actorData->mediaPlayerID;

		MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();

		bool muted;
		if (!state->muted(playerID, muted))
		{
			core::Debug::Log("OnToggleMuteCallback::MediaPlayerID does exist.\nActor id: %u, Media player id: %u", actorID, playerID);
			return;
		}

		// Mute/unmute accordingly.
		muted ? state->UnMutePlayer(playerID) : state->MutePlayer(playerID);

		// Update the gui params.
		m_ActorGuiData[actorID].actorParams.muted = !muted;
		m_ActorGuiData[0].actorParams.muted = state->allMuted();
	}

	void AnnotationState::OnToggleMuteOthersCallback(uint32 actorID)
	{
		// Retrieve the media player id for the actor.
		const OCMActorData* actorData = m_Project->GetActor(actorID);
		uint32 playerID = actorData->mediaPlayerID;

		MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();


		// After calling this function, there is always at least one media player that is not muted.
		m_ActorGuiData[0].actorParams.muted = false;

		for (const uint32& pid : state->MediaPlayerIDs())
		{
			// Skip the actor's media player.
			if (pid == playerID) continue;

			bool muted;
			state->muted(pid, muted);

			// If *any* other media player is not muted, we mute all the other 
			// players and unmute the actor's player.
			if (!muted)
			{
				state->MuteAll();
				state->UnMutePlayer(playerID);

				// Update the actor gui params.
				for (auto& kv : m_ActorGuiData)
				{
					// Do not mute the project state.
					if (kv.first == 0) continue;

					kv.second.actorParams.muted = true;
				}

				m_ActorGuiData[actorID].actorParams.muted = false;


				return;
			}
		}

		// Update the actor gui params.
		for (auto& kv : m_ActorGuiData) kv.second.actorParams.muted = false;


		// All media players were muted. Unmute them all.
		state->UnMuteAll();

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

		uint32 playerID = m_Project->GetActor(actorID)->mediaPlayerID;
		MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();

		bool displayVideoPlayer = gdata.actorParams.showVideoPlayer = !gdata.actorParams.showVideoPlayer;

		// Set state accordingly.
		displayVideoPlayer ? state->EnableVideoPlayerGui(playerID) : state->DisableVideoPlayerGui(playerID);
	}

	void AnnotationState::OnVolumeChangeCalback(uint32 actorID, float32 volume)
	{
		ImGuiEx::ActorGuiData& gdata = m_ActorGuiData[actorID];

		MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();

		// Change master volume.
		if (actorID == 0)
		{
			state->SetMasterVolume(volume);
			m_TimelineGuiCtx.masterVolume = volume;

			// Unmute all media players whenever we adjust the master volume.
			state->UnMuteAll();

			// Update the gui state.
			for (auto& guiData : MapRange<uint32, ImGuiEx::ActorGuiData>{ &m_ActorGuiData })
			{
				guiData.actorParams.muted = false;
			}
		}
		// Change actor volume.
		else
		{
			uint32 playerID = m_Project->GetActor(actorID)->mediaPlayerID;
			state->SetPlayerVolume(playerID, volume);
			state->UnMutePlayer(playerID);
		}

		gdata.actorParams.volume = volume;
		gdata.actorParams.muted = false;

		// After calling this callback function, there is always one player that is not muted.
		m_ActorGuiData[0].actorParams.muted = false;
	}

	void AnnotationState::OnActorLabelChangeCallback(uint32 actorID)
	{
		m_DisplayActorLabelChangeOverlayGui = true;
		m_ActorLabelChangeID = actorID;
	}


	void AnnotationState::OnToggleMuteAllCallback()
	{
		MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();

		bool mute = !state->allMuted();

		if (mute) state->MuteAll();
		else state->UnMuteAll();

		// Update gui states.
		for (auto& actor : MapRange<uint32, ImGuiEx::ActorGuiData>{ &m_ActorGuiData })
		{
			actor.actorParams.muted = mute;
		}
	}


	void AnnotationState::OnNoSeekCallback(int64 pts)
	{
		MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();
		state->Pause();
		state->SetPtsNoSeek(pts);
	}

	void AnnotationState::OnSeekCallback(int64 pts)
	{
		MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();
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
		m_Project->ToggleSelectItem(identifier);
	}


	bool AnnotationState::OnActorAddCallback(uint32 actorID, string mediaPath, uint32& mediaPlayerID)
	{
		// Check if a media player exists for the actor.
		// We may already query the project for the actor data
		// since this is added before the callback function finishes.
		// If this callback function fails, the OCMProject internally
		// removes the actor data.
		const OCMActorData* actor = m_Project->GetActor(actorID);

		if (!actor) return false; // Something went wrong.

		// Check if the actor already contains a media player.
		MediaPlayerState* mediaState = OpenComm::GetStateMachine().FindState<MediaPlayerState>();

		// Check if the actor is already associated with a media player.
		if (!mediaState->MediaPlayerExists(actor->mediaPlayerID))
		{
			// Construct a media player from the media.
			std::unique_ptr<MediaPlayer> player = MediaPlayer::Create(mediaPath);
			// Failed to construct media player.
			if (!player) return false;

			// Assign the media player id.
			mediaPlayerID = player->id();

			// Add to media player state.
			mediaState->AddMediaPlayer(std::move(player));
		}

		// Setup the gui state.
		SetupActorGuiState(actorID);
		// Reset the timeline gui context.
		SetupTimelineGuiContext();
		// Fix project gui state.
		m_ActorGuiData[0].actorParams.muted = mediaState->allMuted();

		return true;
	}

	bool AnnotationState::OnActorRemoveCallback(uint32 actorID, uint32 mediaPlayerID)
	{
		// Remove gui state.
		auto it = m_ActorGuiData.find(actorID);
		if (it != m_ActorGuiData.end()) m_ActorGuiData.erase(it);

		// Remove from media player state.
		MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();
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

	std::unique_ptr<AnnotationState> AnnotationState::CreateLoadFromDisk()
	{
		string path;

		if (!FileDialogUtils::SelectSingleFileDialog(path, "Project file", { "*.ocm" }))
		{
			// Return faillure when user did not successfully selected a file. 
			return nullptr;
		}

		// Create the project.
		std::unique_ptr<OCMProject> project = OCMProject::Load(path);

		// Return faillure when no project could be created from the selected file.
		if (!project)
		{
			return nullptr;
		}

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

		if (handler.KeyDown(Key::LeftControl))
		{
			if (handler.KeyPressed(Key::Z))
			{
				m_Project->RevertCommand();
			}

			if (handler.KeyPressed(Key::Y))
			{
				m_Project->RedoCommand();
			}

			// Add keyframe annotation to the project.
			if (handler.KeyPressed(Key::K) && !m_AddAnnotationActive)
			{

				m_AddAnnotationActive = true;

				for (auto& kv : m_ActorGuiData)
				{
					ImGuiEx::AddAnnotationLayerParams params
					{
						true,
						[&](uint32 id, int64 start, int64 end)
						{
							m_AddAnnotationActive = false;
							// Add annotation to project.
							uint32 dummy;
							m_Project->AddAnnotation(id, { 0, start, end }, dummy);

							m_ClearAddAnnotationLayers = true;
						}
					};

					kv.second.layers.push_back
					(
						std::make_unique<ImGuiEx::AddAnnotationLayer>(params)
					);
				}
			}

			// Add timespan annotation to the project.
			if (handler.KeyPressed(Key::T) && !m_AddAnnotationActive)
			{
				m_AddAnnotationActive = true;

				for (auto& kv : m_ActorGuiData)
				{
					ImGuiEx::AddAnnotationLayerParams params
					{
						false,
						[&](uint32 id, int64 start, int64 end)
						{
							m_AddAnnotationActive = false;
							// Add annotation to project.
							uint32 dummy;
							m_Project->AddAnnotation(id, { 0, start, end }, dummy);


							m_ClearAddAnnotationLayers = true;
						}
					};

					kv.second.layers.push_back
					(
						std::make_unique<ImGuiEx::AddAnnotationLayer>(params)
					);
				}
			}
		}

		if (handler.KeyPressed(Key::F))
		{
			ImGuiEx::TimelineGuiLayer::FocusOn(m_TimelineGuiCtx, OpenComm::GetStateMachine().FindState<MediaPlayerState>()->pts());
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
	}

	void AnnotationState::Draw(float64 dt)
	{

	}

	void AnnotationState::Gui(float64 dt)
	{
		using namespace ImGuiEx;

		AppState::Gui(dt);

		// Update annotation gui context.
		MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();
		m_TimelineGuiCtx.pts = state->pts();

		if (BeginAnnotationTimelineGui(m_TimelineGuiCtx))
		{
			for (auto& kv : m_ActorGuiData)
			{
				// Enable/disable all layers according to the actor params.
				uint32 actorID = kv.first;
				ActorGuiParams& params = kv.second.actorParams;

				std::vector<std::unique_ptr<TimelineGuiLayer>>& layers = kv.second.layers;

				for (std::unique_ptr<ImGuiEx::TimelineGuiLayer>& layer : layers)
				{
					ThumbnailLayer* thmbLayer = dynamic_cast<ThumbnailLayer*>(layer.get());
					AudioWaveLayer* waveLayer = dynamic_cast<AudioWaveLayer*>(layer.get());

					if (thmbLayer)
					{
						thmbLayer->active = params.showThumbnails;
					}
					else if (waveLayer)
					{
						waveLayer->active = !params.showThumbnails;
					}


				}

				ConstructActorTimelineGui(m_TimelineGuiCtx, kv.second);
			}

			EndAnnotationTimelineGui(m_TimelineGuiCtx);
		}



		// Display the overview window for the annotations.
		AnnotationOverviewParams annotationOverviewParams
		{
			[&](ObjectIdentifier identifier, string label)
			{
				m_Project->SetAnnotationLabel(identifier, label);
			},
			[&](ObjectIdentifier identifier)
			{
				// Deleting item automatically deselects and chains commands as well.
				Annotation dummy;
				m_Project->DeleteAnnotation(identifier, dummy);
			},
			[&](ObjectIdentifier identifier)
			{
				m_Project->ToggleSelectItem(identifier);
			},
			[&](ObjectIdentifier identifier, string desc)
			{
				m_Project->SetAnnotationDescription(identifier, desc);
			}
		};
		CreateAnnotationOverviewGui(annotationOverviewParams, m_TimelineGuiCtx, *m_Project);


		/* Popup overlay windows. */


		// Display the overview window for the labels.
		if (m_DisplayLabelOverviewGui)
		{

			LabelOverviewGuiParams labelOverviewParams;
			labelOverviewParams.displayWindow = &m_DisplayLabelOverviewGui;

			labelOverviewParams.onItemMove = [&](int32 a, int32 b) { m_Project->MoveLabel(a, b); };
			labelOverviewParams.onItemDelete = [&](int32 a) { m_Project->RemoveLabel(m_Project->GetLabels()[a]); };
			labelOverviewParams.onItemAdd = [&]() { m_DisplayLabelAddOverlay = true; };
			labelOverviewParams.onItemModify = [&](int32 a)
				{
					m_DisplayLabelModifyOverlay = true;
					m_LabelModifyIndex = a;
				};

			ImGuiEx::CreateLabelOverviewGui(m_Project->GetLabels(), labelOverviewParams);
		}


		// Display the pop-up for modifying a label.
		if (m_DisplayLabelModifyOverlay)
		{
			ImGuiEx::InputTextOverlayParams params{};
			params.text = m_Project->GetLabels()[m_LabelModifyIndex];
			params.maxInputLength = 24;
			params.inputTextLabel = "Label ";

			params.onOK = [&](string newLabel)
				{
					m_Project->RenameLabel(m_Project->GetLabels()[m_LabelModifyIndex], newLabel);
					m_DisplayLabelModifyOverlay = false;
					m_LabelModifyIndex = -1;
				};

			params.onCancel = [&]()
				{
					m_DisplayLabelModifyOverlay = false;
					m_LabelModifyIndex = -1;
				};

			ImGuiEx::InputTextOverlay("Change label", params);

		}


		// Display the pop-up for adding a label.
		if (m_DisplayLabelAddOverlay)
		{
			ImGuiEx::InputTextOverlayParams params{};
			params.text = string("");
			params.maxInputLength = 24;
			params.inputTextLabel = "Label ";

			params.onOK = [&](string label)
				{
					m_Project->AddLabel(label);
					m_DisplayLabelAddOverlay = false;
				};

			params.onCancel = [&]()
				{
					m_DisplayLabelAddOverlay = false;
				};


			ImGuiEx::InputTextOverlay("Add label", params);
		}


		// Display the pop-up for changing an actor label.
		if (m_DisplayActorLabelChangeOverlayGui)
		{

			string popupTitle;
			ImGuiEx::InputTextOverlayParams params{};
			params.maxInputLength = 24;

			// Set parameters for the project.
			if (m_ActorLabelChangeID == 0)
			{
				popupTitle = string("Change project name");

				params.text = m_Project->ProjectName();
				params.inputTextLabel = "Project name ";

				params.onOK = [&](string name)
					{

						m_DisplayActorLabelChangeOverlayGui = false;
						if (m_Project->ChangeProjectName(name))
						{
							m_ActorGuiData[m_ActorLabelChangeID].actorParams.label = m_Project->ProjectName();
						}
					};

				params.onCancel = [&]()
					{
						m_DisplayActorLabelChangeOverlayGui = false;
					};
			}
			// Set parameters for an actor.
			else
			{
				popupTitle = string("Change actor name");

				params.text = m_Project->GetActor(m_ActorLabelChangeID)->label;
				params.inputTextLabel = "Actor name ";

				params.onOK = [&](string name)
					{
						m_DisplayActorLabelChangeOverlayGui = false;
						if (m_Project->ChangeActorName(m_ActorLabelChangeID, name))
						{
							m_ActorGuiData[m_ActorLabelChangeID].actorParams.label = m_Project->GetActor(m_ActorLabelChangeID)->label;
						}
					};

				params.onCancel = [&]()
					{
						m_DisplayActorLabelChangeOverlayGui = false;
					};
			}


			ImGuiEx::InputTextOverlay(popupTitle, params);
		}



		// Display the pop-up for removing an actor.
		if (m_DisplayRemoveActorOverlay)
		{
			string popupTitle("Remove actor");

			ImGuiEx::DropdownOverlayParams params;
			params.dropdownLabel = string("Actor ");
			params.selected = 0;
			params.onCancel = [&]() {m_DisplayRemoveActorOverlay = false; };

			// Construct options parameter.
			for (auto& actor : m_Project->Actors())
			{
				params.options.push_back(actor.label);
			}

			params.onOK = [&](int32 selected, std::vector<string> options)
				{
					// Find the corresponding actor.
					string actorLabel = options[selected];
					uint32 actorID = UINT32_MAX;

					for (auto& actor : m_Project->Actors())
					{
						if (actor.label == actorLabel)
						{
							actorID = actor.actorID;
							break;
						}
					}

					// Remove the actor from the project.
					RemoveActor(actorID);

					m_DisplayRemoveActorOverlay = false;
				};


		}
	}

}; // End of namespace app.