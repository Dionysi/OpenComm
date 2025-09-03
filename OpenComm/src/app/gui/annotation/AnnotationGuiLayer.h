#pragma once
#include "types.h"


#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>

#include "AnnotationGuiContext.h"

namespace app
{

	namespace ImGuiEx
	{
		struct AnnotationGuiLayer
		{
			/*
			* Indicates if the layer should be drawn.
			*/
			bool active = true;

			virtual ~AnnotationGuiLayer() = default;

			/*
			* Draw commands for drawing the GUI for this layer.
			* @param[in] drawlist				Layer-specific drawlist.
			* @param[in] ctx					Annotation gui context shared between layers.
			* @param[in] bb						Content region available. When a layer enables user-input
			*									it needs to call ImGui::ItemAdd(id, bb).
			* @param[in] layerIndex				Index of the layer. Used for generating unique id's.
			* @param[in] actorID				Id for the actor for which the layer is currently being drawn.
			*/
			void DrawGui(ImDrawList* drawlist, AnnotationGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, uint64 offset);

			/*
			* Retrieve the internal annotation gui context data.
			*/
			static AnnotationGuiCtxInternal& GetInternalCtx(AnnotationGuiCtx& ctx);

		protected:


			/*
			* Draw commands for drawing the GUI for this layer.
			* @param[in] drawlist				Layer-specific drawlist.
			* @param[in] ctx					Annotation gui context shared between layers.
			* @param[in] bb						Content region available. When a layer enables user-input
			*									it needs to call ImGui::ItemAdd(id, bb).
			* @param[in] layerIndex				Index of the layer. Used for generating unique id's.
			* @param[in] actorID				Id for the actor for which the layer is currently being drawn.
			* @param[in] offset					Media playback offset in ms for the actor. Each element that
			*									starts at time 'n' ms should draw their gui elements at time
			*									n + offset.
			*/
			virtual void DrawGuiInternal(ImDrawList* drawlist, AnnotationGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, uint64 offset) = 0;

			/*
			* Calculates the total number of visible milliseconds in the annotation tool.
			* @param[in] ctx			Annotation context for the current layer.
			* @param[in] width			Content area width.
			* @returns					The number of milliseconds visible in the timeline.
			*/
			int32 GetVisibleMilliseconds(AnnotationGuiCtx& ctx, float32 width);

			/*
			* Compute the presentation timestamp for the first pixel in the layer.
			* @param[in] ctx			Annotation context for the current layer.
			* @param[in] width			Content area width.
			* @returns					The presentation timestamp for the first pixel in milliseconds.
			*/
			int32 GetPresentatonTimeOffset(AnnotationGuiCtx& ctx, float32 width);

			/*
			* Focus annotation gui on the given presentation time.
			* @param[in] pts			Presentation time in ms.
			*/
			void FocusOn(int64 pts);
		};


	}; // End of namespace ImGuiEx.

}; // End of namespace app.

