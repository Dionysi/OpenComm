#include "AnnotationState.h"

#include "OpenComm.h"

#include "MediaPlayerState.h"
#include "app/app_states/AppStateMachine.h"
#include "app/utilities/FileDialogUtils.h"
#include "app/utilities/StringUtils.h"

#include "app/gui/annotation/timeline/TimelineGui.h"
#include "app/gui/annotation/timeline/layers/ScrubberLayer.h"
#include "app/gui/annotation/timeline/layers/AudioWaveLayer.h"
#include "app/gui/annotation/timeline/layers/ThumbnailLayer.h"
#include "app/gui/annotation/timeline/layers/InvisibleScrubberLayer.h"
#include "app/gui/annotation/timeline/layers/TimespanAnnotationLayer.h"
#include "app/gui/annotation/timeline/layers/KeyframeAnnotationLayer.h"
#include "app/gui/annotation/timeline/layers/SpeechSegmentLayer.h"

#include "app/gui/annotation/overview/AnnotationOverviewGui.h"
#include "app/gui/annotation/overview/LabelOverviewGui.h"

#include "app/gui/overlays/TextInputOverlay.h"

#include <IconFontCppHeaders/IconsFontAwesome7.h>
#include <core/debug/Log.h>
#include <iostream>


namespace app
{

	bool AnnotationState::SetupMediaPlayerState(OCMProject& project)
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
			if (MediaPlayer* player = mps->GetMediaPlayer(actor.actorID))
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
			if (FileDialogUtils::SelectSingleFileDialog(mediaPath, "", { "*.mp3", "*.mp4", "*.wav", "*.mkv" }))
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
					actor.mediaPlayerID = mediaPlayer->GetID();
					actor.label = actor.label.empty() ?
						actor.label = StringUtils::ExtractFileNameFromUrl(mediaPath) :
						actor.label;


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

	AnnotationState::AnnotationState(std::unique_ptr<OCMProject> project)
		: m_Project(std::move(project))
	{
		SetMenuItems();

		SetupGuiLayers();

		// Setup the gui context.
		m_TimelineGuiCtx.minPts = 0;
		m_TimelineGuiCtx.maxPts = 0;

		// State should always exist since the CreateXXX functions always call SetupMediaPlayerState(...). 
		MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();

		for (MediaPlayer& mp : state->MediaPlayers())
		{
			m_TimelineGuiCtx.maxPts = glm::max(m_TimelineGuiCtx.maxPts, mp.GetMetaData().duration - mp.GetMetaData().playbackOffset);
		}

		// TODO: remove code below after testing is finished.

		uint32 id;

		string label("Test");
		string label2("Test");
		string label3("Test123");
		m_Project->AddLabel(label);
		m_Project->AddLabel(label2);
		m_Project->AddLabel(label3);

		// Add two annotations for first actor.
		for (const auto& actor : m_Project->Actors())
		{

			m_Project->AddTimespanAnnotation
			(
				actor.actorID,
				{
					0,
					750,
					{
						"test2",
						"This is a test description for an annotation label."
					}
				},
				id
			);

			//m_Project->SetItemLabel({ id, actor.actorID }, label);
			//m_Project->ToggleSelectItem({ id, actor.actorID });


			m_Project->AddTimespanAnnotation
			(
				actor.actorID,
				{
					3000,
					4500,
					{
						"",
						"This is a test description for an annotation label. This description is a little bit longer than the previous."
					}
				},
				id
			);
			m_Project->SetItemLabel({ id, actor.actorID }, label);

			// Chain within a chain.
			m_Project->StartCommandChain();
			m_Project->AddKeyframeAnnotation
			(
				actor.actorID,
				{
					1000,
					{
						"",
						"This is a long description"
					}
				},
				id
			);
			m_Project->SetItemLabel({ id, actor.actorID }, label);
			//m_Project->ToggleSelectItem({ id, actor.actorID });

			// No label
			m_Project->AddKeyframeAnnotation
			(
				actor.actorID,
				{
					2300,
					{
						"",
						"This is a long description"
					}
				},
				id
			);
			m_Project->SetItemLabel({ id, actor.actorID }, label);
			//m_Project->ToggleSelectItem({ id, actor.actorID });

			m_Project->AddSpeechSegment
			(
				actor.actorID,
				{
					1150,
					1400,
					"*yawns*"
				},
				id
			);
			m_Project->ToggleSelectItem({ id, actor.actorID });

			break;
		}
	}


	void AnnotationState::SetMenuItems()
	{


		// Add actor.
		AddMenuItem
		(
			m_ProjectGroupLabel,
			{
				"\xee\x95\x81 Add actor",
				&s_MenuItemEnabled,
				nullptr,
				[&]()
				{
				// TODO: add actor to project.
			},
			core::KeyCombo
			{
				// No key-combo for this action.
			}
			}
		);

		// Remove actor.
		AddMenuItem
		(
			m_ProjectGroupLabel,
			{
				"\xee\x95\x80 Remove actor",
				&s_MenuItemEnabled,
				nullptr,
				[&]()
				{
				// TODO: remove actor from project.
				// TODO: show warning:	Are you sure that you want to delete the actor from the project.
				//						this action cannot be undone. 
				// TODO: final screen:	Delete actor.
				},
				core::KeyCombo
				{
				// No key-combo for this action.
			}
			}
		);

		AddMenuItem
		(
			m_ViewGroupLabel,
			{
				(string(ICON_FA_TAG) + string(" Labels overview")).c_str(),
				&s_MenuItemEnabled,
				&m_DisplayLabelOverviewGui,
				[&]()
				{
				//m_DisplayLabelOverviewGui = !m_DisplayLabelOverviewGui;
			},
			core::KeyCombo
			{

			}
			}

		);


	}

	void AnnotationState::SetupGuiLayers()
	{
		MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();

		std::vector<std::unique_ptr<ImGuiEx::TimelineGuiLayer>> projectLayers;
		std::unique_ptr<ImGuiEx::ScrubberLayer> scrubberLayer = std::make_unique<ImGuiEx::ScrubberLayer>
			(
				[&](uint64 pts)
				{
					MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();

					state->Pause();
					state->SetPtsNoSeek(pts);
				},
				[&](uint64 pts)
				{
					OpenComm::GetStateMachine().FindState<MediaPlayerState>()->Seek(pts);
				}
			);
		projectLayers.push_back(std::move(scrubberLayer));

		// Add actor gui for the project itself.
		m_ActorGuiData[0] =
		{
			{
				0,
				0,
				m_Project->ProjectName(),															// label;
				false,																					// hasVideo;
				false,																					// muted;
				1.0f,																					// volume;
				false,																					// showThumbnails;
				true,																					// showVideoPlayer;
				0.0f,																					// minVolume;
				4.0f,																					// maxVolume;
				[&](uint32 id)																			// onToggleMute;
				{
					MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();

					// Check if any of the media players is not muted.
					// In this case we mute all the media players.
					for (const uint32& id : state->MediaPlayerIDs())
					{
						if (!state->muted(id))
						{
							state->MuteAll();
							return;
						}
					}

					// All media players were muted, unmute all.
					state->UnMuteAll();

				},
				[&](uint32 id)  // onToggleMuteOthers;
				{

				},
				[&](uint32 id) // onToggleThumbnails;
				{
					m_ActorGuiData[id].actorParams.showThumbnails = !m_ActorGuiData[id].actorParams.showThumbnails;
				},
				[&](uint32 id)  // onToggleVideoPlayer;
				{
					m_ActorGuiData[id].actorParams.showVideoPlayer = !m_ActorGuiData[id].actorParams.showVideoPlayer;
				},
				[&](uint32 id, float32 volume)	// onVolumeChange;
				{

				}
			},
			std::move(projectLayers)
		};


		for (const auto& actor : m_Project->Actors())
		{
			m_ActorGuiData[actor.actorID] =
			{
				{
					actor.actorID,
					actor.playbackOffset,
					actor.label,																			// label;
					dynamic_cast<VideoPlayer*>(state->GetMediaPlayer(actor.mediaPlayerID)) != nullptr,		// hasVideo;
					false,																					// muted;
					1.0f,																					// volume;
					false,																					// showThumbnails;
					true,																					// showVideoPlayer;
					0.0f,																					// minVolume;
					4.0f,																					// maxVolume;
					[&](uint32 id)																			// onToggleMute;
					{
						MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();

						if (!state)
						{
							m_ActorGuiData[id].actorParams.muted = !m_ActorGuiData[id].actorParams.muted;
							return;
						}

						MediaPlayer* mediaPlayer = state->GetMediaPlayer(actor.mediaPlayerID);

						if (!mediaPlayer)
						{
							return;
						}

						if (mediaPlayer->muted())
						{
							mediaPlayer->UnMute();
							m_ActorGuiData[id].actorParams.muted = false;
						}
						else
						{
							mediaPlayer->Mute();
							m_ActorGuiData[id].actorParams.muted = true;
						}
					},
					[&](uint32 id)  // onToggleMuteOthers;
					{

					},
					[&](uint32 id) // onToggleThumbnails;
					{
						m_ActorGuiData[id].actorParams.showThumbnails = !m_ActorGuiData[id].actorParams.showThumbnails;
					},
					[&](uint32 id)  // onToggleVideoPlayer;
					{
						m_ActorGuiData[id].actorParams.showVideoPlayer = !m_ActorGuiData[id].actorParams.showVideoPlayer;
					},
					[&](uint32 id, float32 volume)	// onVolumeChange;
					{
						MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();

						m_ActorGuiData[id].actorParams.muted = false;
						m_ActorGuiData[id].actorParams.volume = volume;

						MediaPlayer* player = state->GetMediaPlayer(actor.mediaPlayerID);

						if (player)
						{
							player->SetVolume(volume);
							player->UnMute();
						}
					}
				},
				SetupActorLayers(actor)
			};
		}
	}

	std::vector<std::unique_ptr<ImGuiEx::TimelineGuiLayer>> AnnotationState::SetupActorLayers(const OCMActorData& actor)
	{
		// Construct the layer stack.
		std::vector<std::unique_ptr<ImGuiEx::TimelineGuiLayer>> layers;

		// Retrieve the MediaPlayerState.
		MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();
		AudioPlayer* player = dynamic_cast<AudioPlayer*>(state->GetMediaPlayer(actor.mediaPlayerID));

		ASSERT_DEBUG(player != nullptr);

		// Setup the invisible scrubber layer.
		layers.push_back
		(
			std::make_unique<ImGuiEx::InvisibleScrubberLayer>
			(
				[&](uint64 pts)
				{
					MediaPlayerState* state = OpenComm::GetStateMachine().FindState<MediaPlayerState>();

					state->Pause();
					state->SetPtsNoSeek(pts);
				},
				[&](uint64 pts)
				{
					OpenComm::GetStateMachine().FindState<MediaPlayerState>()->Seek(pts);
				}
			)
		);

		// Setup the audio wave layer.
		layers.push_back
		(
			std::make_unique<ImGuiEx::AudioWaveLayer>
			(
				ImGuiEx::AudioWaveLayer::ExtractWaveLayerData(player->GetAudioData(), 1000),
				player->GetMetaData().duration
			)
		);


		// Setup the thumbnail layer if a video player exists for the stream.
		VideoPlayer* videoPlayer = dynamic_cast<VideoPlayer*>(state->GetMediaPlayer(actor.mediaPlayerID));
		if (videoPlayer)
		{
			// Extract the thumbnails from the video player.
			uint32 width = uint32((float32)videoPlayer->videoPlayerData().frameWidth * (ImGuiEx::GetActorTimelineGuiHeight() / (float32)videoPlayer->videoPlayerData().frameHeight));
			uint32 height = ImGuiEx::GetActorTimelineGuiHeight();
			constexpr uint64 maxThumbnails = 192;
			uint64 interval = ImMin(1000llu, videoPlayer->GetMetaData().duration * 1000llu / maxThumbnails);

			std::vector<Thumbnail> thumbnails = videoPlayer->ExtractThumbnails(width, height, interval);

			if (thumbnails.size() > 0)
			{

				ImGuiEx::ThumbnailLayerData thumbnailLayerData;
				thumbnailLayerData.width = width;
				thumbnailLayerData.height = height;
				thumbnailLayerData.interval = interval;
				thumbnailLayerData.thumbnails = thumbnails;

				layers.push_back
				(
					std::make_unique<ImGuiEx::ThumbnailLayer>
					(
						thumbnailLayerData,
						player->GetMetaData().duration
					)
				);
			}
		}

		layers.push_back
		(
			std::make_unique<ImGuiEx::TimespanAnnotationLayer>
			(
				ImGuiEx::TimeSpanAnnotationLayerParams
				{
					&actor.timespanAnnotations,
					&m_Project->GetSelectedItems(),
					[&](ObjectIdentifier id, int64 a, int64 b)		// onAnnotationChange
					{
					// Indicate that we are only commiting "mock" changes.
					m_Project->StartMock();

					m_Project->AdjustTimespanStartEnd(id, a, b);
				},
				[&](ObjectIdentifier id, int64 a, int64 b)		// onAnnotationChangeEnd
				{
					// Clear the mock stack.
					m_Project->ClearMock();
					// Commit the final adjustmentto the project.
					m_Project->AdjustTimespanStartEnd(id, a, b);
				},
				[&](ObjectIdentifier id)						// onSelected
				{
					m_Project->ToggleSelectItem(id);
				}
				}
			)
		);

		layers.push_back
		(
			std::make_unique<ImGuiEx::KeyframeAnnotationLayer>
			(
				ImGuiEx::KeyframeAnnotationLayerParams
				{
					&actor.keyframeAnnotations,
					&m_Project->GetSelectedItems(),
					[&](ObjectIdentifier id, int64 a)		// onAnnotationChange
					{
					// Indicate that we are only commiting "mock" changes.
					m_Project->StartMock();

					m_Project->AdjustKeyframeTimestamp(id, a);

				},
				[&](ObjectIdentifier id, int64 a)		// onAnnotationChangeEnd
				{
					// Clear the mock stack.
					m_Project->ClearMock();
					// Commit the final adjustmentto the project.
					m_Project->AdjustKeyframeTimestamp(id, a);
				},
				[&](ObjectIdentifier id)				// onSelected
				{
					m_Project->ToggleSelectItem(id);
				}
				}
			)
		);

		layers.push_back
		(
			std::make_unique<ImGuiEx::SpeechSegmentLayer>
			(
				ImGuiEx::SpeechSegmentLayerParams
				{
					false,
					&actor.speechSegments,
					&m_Project->GetSelectedItems(),
					[&](ObjectIdentifier id, int64 a, int64 b)		// onSegmentChange
					{
					// Indicate that we are only commiting "mock" changes.
					m_Project->StartMock();
					m_Project->AdjustSpeechSegmentStartEnd(id, a, b);

				},
				[&](ObjectIdentifier id, int64 a, int64 b)		// onSegmentChangeEnd
				{
					// Clear the mock stack.
					m_Project->ClearMock();
					// Commit the final adjustmentto the project.
					m_Project->AdjustSpeechSegmentStartEnd(id, a, b);

				},
				[&](ObjectIdentifier id)						// onSelected
				{
					m_Project->ToggleSelectItem(id);
				}
				}
			)
		);


		return layers;
	}


	std::unique_ptr<AnnotationState> AnnotationState::CreateNewProject(string name)
	{
		ProjectCreateData createData
		{
			name,		// Project name.
			{}			// Actor create data (empty).
		};

		// Try to create the project.
		return CreateNewProject(createData);
	}

	std::unique_ptr<AnnotationState> AnnotationState::CreateNewProject(ProjectCreateData createData)
	{
		// Create new project.
		std::unique_ptr<OCMProject> project = OCMProject::Create(createData);

		// If failed to create project return nullptr.
		if (!project)
		{
			return nullptr;
		}

		// Setup the media player state.
		if (!SetupMediaPlayerState(*project))
		{
			return nullptr;
		}

		return std::unique_ptr<AnnotationState>(new AnnotationState(std::move(project)));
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
		if (!SetupMediaPlayerState(*project))
		{
			return nullptr;
		}


		return std::unique_ptr<AnnotationState>(new AnnotationState(std::move(project)));
	}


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
		}

		if (handler.KeyPressed(Key::F))
		{
			ImGuiEx::TimelineGuiLayer::FocusOn(m_TimelineGuiCtx, OpenComm::GetStateMachine().FindState<MediaPlayerState>()->pts());
		}

		return false;
	}

	void AnnotationState::Tick(float64 dt)
	{

	}

	void AnnotationState::Draw(float64 dt)
	{

	}

	void AnnotationState::Gui(float64 dt)
	{
		using namespace ImGuiEx;

		AppState::Gui(dt);

		// Update annotation gui context.
		m_TimelineGuiCtx.pts = OpenComm::GetStateMachine().FindState<MediaPlayerState>()->pts();

		if (BeginAnnotationTimelineGui(m_TimelineGuiCtx))
		{
			for (auto& kv : m_ActorGuiData)
			{
				// Enable/disable all layers according to the actor params.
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
				m_Project->SetItemLabel(identifier, label);
			},
			[&](ObjectIdentifier identifier)
			{
				// Deleting item automatically deselects and chains commands as well.
				m_Project->DeleteItem(identifier);
			},
			[&](ObjectIdentifier identifier)
			{
				m_Project->ToggleSelectItem(identifier);
			},
			[&](ObjectIdentifier identifier, string desc)
			{
				m_Project->SetItemDescription(identifier, desc);
			}
		};
		CreateAnnotationOverviewGui(annotationOverviewParams, m_TimelineGuiCtx, *m_Project);


		// Display the overview window for the labels.
		if (m_DisplayLabelOverviewGui)
		{
			LabelOverviewGuiParams labelOverviewParams
			{
				&m_DisplayLabelOverviewGui,
				[&](int32 a, int32 b)													// onItemMove.
				{
					m_Project->MoveLabel(a, b);
				},
				[&](int32 a) { m_Project->RemoveLabel(m_Project->GetLabels()[a]); },	// onItemDelete.
				[&](int32 a)															// onItemModify.
				{ 
					m_DisplayLabelModifyOverlay = true; 
					m_LabelModifyIndex = a;
				},
				[&]() { m_DisplayLabelAddOverlay = true; }								// onItemAdd.
			};
			ImGuiEx::CreateLabelOverviewGui(m_Project->GetLabels(), labelOverviewParams);
		}


		// Display the pop-up for modifying a label.
		if (m_DisplayLabelModifyOverlay)
		{
			ImGuiEx::InputTextOverlayParams params
			{

				m_Project->GetLabels()[m_LabelModifyIndex],
				24,
				"Label ",
				[&](string newLabel)
				{
					m_Project->RenameLabel(m_Project->GetLabels()[m_LabelModifyIndex], newLabel);
					m_DisplayLabelModifyOverlay = false;
					m_LabelModifyIndex = -1;
				},
				[&]()
				{
					m_DisplayLabelModifyOverlay = false;
					m_LabelModifyIndex = -1;
				}
			};
			ImGuiEx::InputTextOverlay("Change label", params);

		}


		// Display the pop-up for adding a label.
		if (m_DisplayLabelAddOverlay)
		{
			ImGuiEx::InputTextOverlayParams params
			{

				string(""),
				24,
				"Label ",
				[&](string label)
				{
					m_Project->AddLabel(label);
					m_DisplayLabelAddOverlay = false;
				},
				[&]()
				{
					m_DisplayLabelAddOverlay = false;
				}
			};
			ImGuiEx::InputTextOverlay("Add label", params);
		}

	}

}; // End of namespace app.