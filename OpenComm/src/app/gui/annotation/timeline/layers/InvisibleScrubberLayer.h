#pragma once
#include "types.h"
#include <functional>

#include "app/gui/annotation/timeline/TimelineGuiLayer.h"


namespace app
{

	namespace ImGuiEx
	{

		struct InvisibleScrubberLayer : public TimelineGuiLayer
		{
			/*
			* Callback function for when the user is scrubbing the timeline.
			*/
			std::function<void(int64)> onScrubbing;
			/*
			* Callback function for when the user end scrubbing the timeline.
			*/
			std::function<void(int64)> onScrubbingEnd;

			/*
			* Initialie the ScrubberLayer with the corresponding callback functions.
			* @param[in] onScrubbing				Callback function for when the user is scrubbing the timeline.
			* @param[in] onSCrubbingEnd				Callback function for when the user stops scrubbing the timeline.
			*/
			InvisibleScrubberLayer(std::function<void(int64)> onScrubbing, std::function<void(int64)> onScrubbingEnd);


		protected:

			/*
			* Draw commands for drawing the GUI for this layer.
			*/
			void DrawGuiInternal(ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset) override;

		};



	}; // End of namespace ImGuiEx.

}; // End of namespace app.
