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
			* Callback function for when the user starts dragging the scrubber.
			*/
			std::function<void()> OnScrubberDrag;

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