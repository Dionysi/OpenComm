#pragma once
#include "types.h"
#include "app/gui/annotation/AnnotationGuiLayer.h"

#include <functional>

namespace app
{

	namespace ImGuiEx
	{

		struct ScrubberLayer : public AnnotationGuiLayer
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
			ScrubberLayer(std::function<void(uint64)> onScrubbing, std::function<void(uint64)> onScrubbingEnd);


			/*
			* Draw commands for drawing the GUI for this layer.
			*/
			void DrawGui(ImDrawList* drawlist, AnnotationGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID) override;

			/*
			* Callback function for when the user interacted with the gui.
			* @param[in] ctx					GUI context.
			* @returns							True if the function "consumes" the interaction.
			*/
			bool OnInteraction(AnnotationGuiCtx& ctx) override;

		private:
			
			/*
			* Calculates the distance between the lines in the scrubber region based on the scrollbar width.
			* @param[in] scrollBarWidth					Width of the scrollbar in pixels.
			* @param[in] contentWidth					Width of the content region in pixels (used as maximum scroll bar size).
			* @param[in] dmin							Minimum distance between lines in pixels.
			* @param[in] dmax							Maximum distance between lines in pixels.
			* @param[in] cycles							Number of "snapback" zoom cycles.
			* @returns									Distance between lines in pixels.
			*/
			int32 CalculateLineDistance(float32 scrollBarWidth, float32 contentWidth, float32 dmin, float32 dmax, float32 cycles);

		};



	}; // End of namespace ImGuiEx.

}; // End of namespace app.
