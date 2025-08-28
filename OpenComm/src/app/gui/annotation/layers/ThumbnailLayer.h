#pragma once
#include "types.h"
#include <vector>
#include "app/gui/annotation/AnnotationGuiLayer.h"
#include "app/media/Thumbnail.h"


namespace app
{

	namespace ImGuiEx
	{
		struct ThumbnailLayerData
		{
			/*
			* Thumbnail image width in pixels.
			*/
			uint32 width;
			/*
			* Thumbnail image height in pixels.
			*/
			uint32 height;
			/*
			* Interval between thumbnails in ms.
			*/
			uint64 interval;

			/*
			* Thumbnails.
			*/
			std::vector<Thumbnail> thumbnails;

		};

		struct ThumbnailLayer : public AnnotationGuiLayer
		{
			/*
			* Duration of media in ms. The total duration 
			* is determined as duration - offset;
			*/
			uint64 duration;
			/*
			* Offset of media in ms.
			*/
			uint64 offset;

			/*
			* Audio data used for rendering the samples to screen.
			* Typically an average-based reduction of the original
			* samples of the corresponding audio stream.
			*/
			ThumbnailLayerData data;

			/*
			* Initialie the ScrubberLayer with the corresponding callback functions.
			* @param[in] onScrubbing				Callback function for when the user is scrubbing the timeline.
			* @param[in] onSCrubbingEnd				Callback function for when the user stops scrubbing the timeline.
			*/
			ThumbnailLayer(ThumbnailLayerData data, uint64 duration, uint64 offset);


		protected:

			/*
			* Draw commands for drawing the GUI for this layer.
			*/
			void DrawGuiInternal(ImDrawList* drawlist, AnnotationGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID) override;


		};



	}; // End of namespace ImGuiEx.

}; // End of namespace app.