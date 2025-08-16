#pragma once
#include "types.h"
#include <functional>
#include "core/window/InputHandler.h"

namespace app
{

	namespace ImGuiEx
	{

		struct MediaControlsParams
		{

			/*
			* Indicates whether the media is currently paused.
			*/
			bool paused;
			/*
			* Current presentation timestamp.
			*/
			uint64 pts;
			/*
			* Starting presentation timestamp.
			*/
			uint64 minPts;
			/*
			* Maximum presentation timestamp.
			*/
			uint64 maxPts;

			/*
			* Indicates if the media controls should be disabled.
			*/
			bool controlsDisabled;

			/*
			* Callback function for when the play/pause button is called.
			*/
			std::function<void()> OnPlayPause;
			/*
			* Callback function for when the next frame button is pressed.
			*/
			std::function<void()> OnNextFrame;
			/*
			* Callback function for when the previous frame button is clicked.
			*/
			std::function<void()> OnPreviousFrame;
			/*
			* Callback function for when the user starts dragging the timeline scrubber.
			* @param[in]				Either the same pts that was passed in the params,
			*							or new pts when the user pressed on the scrubber-line
			*							outside of the little circle that appears when the user
			*							hovers the scrubber.
			*							This value can be used to immediately seek to the new
			*							presentation time in the app, or can be ignored if we
			*							simply want the user to scroll through the timeline only.
			* @returns					True if a long scrubbing interaction should be started. False
			*							if the scrubbing should be suppressed.
			*/
			std::function<bool(uint64)> OnScrubbingStart;
			/*
			* Callback function for when the user is dragging the timeline scrubber.
			* @param[in]				The new pts for the media.
			*/
			std::function<void(uint64)> OnScrubberDrag;
			/*
			* Callback function for when the user stops scrubbing the timeline.  
			* @param[in]				The pts for when the user stopped scrubbing the timeline.
			*/
			std::function<void(uint64)> OnScrubbingEnd;

			/*
			* Indicates if a "long" scrubbing interaction was previously started.
			* Set internally.
			*/
			bool _isScrubbing = false;

		}; // End of struct MediaControlsParams.

		
		/*
		* Constructs a simple GUI for controlling media.
		* @param[in] input					Inputhandler for polling user input.
		* @param[in] contentScaleY			Window's vertical content scaling.
		* @param[in] params					Parameters for drawing the GUI and handling callbacks correctly.
		*/
		void MediaControlsGui(core::InputHandler& input, float32 contentScaleY, MediaControlsParams& params);

	}; // End of namespace ImGuiEx.

}; // End of namespace app.