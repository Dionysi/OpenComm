#pragma once
#include "types.h"
#include "app/gui/annotation/AnnotationGuiLayer.h"

#include <functional>

namespace app
{

	namespace ImGuiEx
	{

		struct InvisibleScrubberLayer : public AnnotationGuiLayer
		{
			/*
			* Callback function for when the user is scrubbing the timeline.
			*/
			std::function<void(uint64)> onScrubbing;
			/*
			* Callback function for when the user end scrubbing the timeline.
			*/
			std::function<void(uint64)> onScrubbingEnd;

			/*
			* Initialie the ScrubberLayer with the corresponding callback functions.
			* @param[in] onScrubbing				Callback function for when the user is scrubbing the timeline.
			* @param[in] onSCrubbingEnd				Callback function for when the user stops scrubbing the timeline.
			*/
			InvisibleScrubberLayer(std::function<void(uint64)> onScrubbing, std::function<void(uint64)> onScrubbingEnd);


		protected:

			/*
			* Draw commands for drawing the GUI for this layer.
			*/
			void DrawGuiInternal(ImDrawList* drawlist, AnnotationGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, uint64 offset) override;

		};



	}; // End of namespace ImGuiEx.

}; // End of namespace app.
