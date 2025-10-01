#pragma once
#include "types.h"
#include <vector>
#include "app/media/Thumbnail.h"
#include "app/gui/annotation/timeline/TimelineGuiLayer.h"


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
			int64 interval;

			/*
			* Thumbnails.
			*/
			std::vector<Thumbnail> thumbnails;

		};

		struct ThumbnailLayer : public TimelineGuiLayer
		{
			/*
			* Duration of media in ms. The total duration 
			* is determined as duration - offset;
			*/
			int64 mediaDuration;

			/*
			* Audio data used for rendering the samples to screen.
			* Typically an average-based reduction of the original
			* samples of the corresponding audio stream.
			*/
			ThumbnailLayerData data;

			/*
			* Indicates if the layer should upload the thumbnail texture pixels to the GPU
			* on the next DrawGuiInternal() call. This is typically used whenever the
			* thumbnails are extracted on a background thread to prevent blocking application
			* flow. 
			*/
			bool uploadTextures = false;

			/*
			* Initialize the ScrubberLayer with the corresponding callback functions.
			*/
			ThumbnailLayer(ThumbnailLayerData data, int64 duration);

			/*
			* Setup the thumbnail layer from a media file.
			* @param[in] mediaPath				Path to the media file.
			* @param[in] width					Thumbnail width
			* @param[in] height					Thumbnail height.
			* @param[in] interval				Minium time between thumbnails in ms.
			*/
			ThumbnailLayer(string mediaPath, int32 width, int32 height, int64 interval);


		protected:

			/*
			* Draw commands for drawing the GUI for this layer.
			*/
			void DrawGuiInternal(ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset) override;


		};



	}; // End of namespace ImGuiEx.

}; // End of namespace app.