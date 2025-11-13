#pragma once
#include "types.h"
#include <vector>
#include <functional>
#include "app/project/OCMProjectData.h"
#include "app/gui/annotation/timeline/TimelineGuiLayer.h"


namespace app
{

	namespace ImGuiEx
	{

		struct AddAnnotationLayerParams
		{
			/*
			* Indicates if we try to add a keyframe annotation (i.e., single point in time: start,
			* and end are the same), or a timespan annotation (i.e., region in time: start != end).
			*/
			bool addKeyframe;

			/*
			* Callback function for when the user adds the annotation to the project.
			* @param[in] actorID				Actor id for who the annotation was added.
			* @param[in] start					Start in milliseconds in local time (i.e., not regarding playback offset).
			* @param[in] end					End in milliseconds in local time (i.e., not regarding playback offset).
			*/
			std::function<void(uint32 actorID, int64 start, int64 end)> onAnnotationAdd;
			/*
			* Callback function indicating that the user canceled the addition of another annotation.
			*/
			std::function<void(uint32 actorID)> onAbort;
		};

		struct AddAnnotationLayer : public TimelineGuiLayer
		{

			AddAnnotationLayerParams params;

			/*
			* Initializes the struct with the required parameters.
			*/
			AddAnnotationLayer(AddAnnotationLayerParams params);


		protected:

			/*
			* Indicates if the user is currently selecting the end of an annotation.
			*/
			bool isSelectingEnd = false;
			/*
			* Start of the annotation selected by the user.
			*/
			int64 start = -1;

			/*
			* Draw commands for drawing the GUI for this layer.
			*/
			void DrawGuiInternal(ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset) override;

			/*
			* Draws the selecting of the start of the annotation.
			*/
			void DrawSelectStart(ImGuiID id, ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset);
			/*
			* Draws the selection of the end of the annotation.
			*/
			void DrawSelectEnd(ImGuiID id, ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset);

		}; // End of struct AddAnnotationLayer.



	}; // End of namespace ImGuiEx.

}; // End of namespace app.