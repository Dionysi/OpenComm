#pragma once
#include "types.h"

#include "TimelineGuiContext.h"
#include "TimelineGuiLayer.h"

#include <vector>
#include <functional>

namespace app
{

	namespace ImGuiEx
	{
		/*
		* Parameters for the control gui.
		*/
		struct ActorGuiParams
		{
			/*
			* Reference to the actor ID.
			*/
			uint32 actorID;
			/*
			* Playback offset in ms.
			*/
			int64 playbackOffset;

			/*
			* Label to be displayed in the control gui region.
			*/
			string label;
			/*
			* Indicates whether the control region has a corresponding video player.
			*/
			bool hasVideo;
			/*
			* Indicates whether the control region has a corresponding audio player.
			*/
			bool hasAudio;

			/*
			* Indicates if the media is currently GetMuted.
			*/
			bool muted;
			/*
			* Current GetVolume level.
			*/
			float32 volume;

			/*
			* Indicates if the timeline gui currently displays the video thumbnails.
			*/
			bool showThumbnails;
			/*
			* Indicates if the MediaPlayerState currently shows the media player's video.
			*/
			bool showVideoPlayer;

			/*
			* Display the button for adjusting an actor's playback offset.
			*/
			bool displayPlaybackOffsetButton;

			/*
			* Minimum GetVolume level.
			*/
			float32 minVolume;
			/*
			* Maximum GetVolume level.
			*/
			float32 maxVolume;

			/*
			* Callback function for when the user presses the mute button.
			* @param[in]				Actor identifier.
			*/
			std::function<void(uint32)> onToggleMute;
			/*
			* Callback function for when the user presses the mute others 
			* callback function.
			* @param[in]				Actor identifier.
			*/
			std::function<void(uint32)> onToggleMuteOthers;
			/*
			* Callback function for when the user presses the toggle for displaying
			* either the audio wave format or the video thumbnails.
			* This button is disabled when the "hasVideo" member is set to false.
			* @param[in]				Actor identifier.
			*/
			std::function<void(uint32)> onToggleThumbnails;
			/*
			* Callback function for when the user presses the show/hide video 
			* player button.
			* @param[in]				Actor identifier.
			*/
			std::function<void(uint32)> onToggleVideoPlayer;
			/*
			* Callback function for when the user pressed on an actor label.
			*/
			std::function<void(uint32)> onLabelChangePressed;


			/* Changing the GetVolume is a long interaction. */
			/*
			* Callback function for when the user is currently changing the GetVolume.
			* @param[in]			Actor identifier.
			* @param[in]			New GetVolume level.
			*/
			std::function<void(uint32, float32)> onVolumeChange;
			/*
			* Indicates that the user finished changing the GetVolume.
			*/
			std::function<void(uint32, float32)> onVolumeChangeEnd;

			/* Changing the playback offset is a long interaction. */
			/*
			* Callback function for when the playback offset for an actor changes.
			* @param[in]				Unique actor ID.
			* @param[in]				Playback offset **adjustment** in milliseconds.
			* @returns					Updated playback offset in milliseconds for displaying in the gui.
			*/
			std::function<int64(uint32, int64)> onPlaybackOffsetChange;
			/*
			* Callback function for when the user finishes the playback offset change interaction.
			* @param[in]				Unique actor ID.
			* @param[in]				Playback offset **adjustment** in milliseconds.
			* @returns					Updated playback offset in milliseconds for displaying in the gui.
			*/
			std::function<int64(uint32, int64)> onPlaybackOffsetChangeEnd;
		};


		/*
		* Stores all data required for constructing the layer-based gui for an actor.
		*/
		struct ActorGuiData
		{
			/*
			* Actor-specific parameters.
			*/
			ActorGuiParams actorParams;
			/*
			* Different layers for building the GUI.
			*/
			std::vector<std::unique_ptr<ImGuiEx::TimelineGuiLayer>> layers;
		};

		/*
		* Setup the GUI window and context for the annotation gui layers. Note that any 
		* call to BeginAnnotationGui() should be followed up with EndAnnotationGui(), 
		* when succeeded.
		* @param[in] ctx			Annotation gui context for communication between layers and actors.
		* @returns					True if successfully created window.
		*/
		bool BeginAnnotationTimelineGui(TimelineGuiCtx& ctx);
		/*
		* Finalizes the annotation gui window and processes any user interactions made.
		* @param[in] ctx			Annotation gui context for communication between layers and actors.
		*/
		void EndAnnotationTimelineGui(TimelineGuiCtx& ctx);

		/*
		* Construct the actor gui based on the layers for the actor.
		* @param[in] ctx				Annotation gui context for communication between layers and actors.
		* @param[in] controlParams		Parameters for constructing the control gui.
		* @param[in] layers				Layers that should be included in the gui.
		* @returns						True if successfully constructed GUI.
		*/
		bool ConstructActorTimelineGui(TimelineGuiCtx& ctx, ActorGuiData& guiData);


		/*
		* Retrieve the height for the actor gui region.
		*/
		float32 GetActorTimelineGuiHeight();

	}; // End of namespace ImGuiEx.

}; // End of namespace app.