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
			bool visible = true;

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
			virtual void DrawGui(ImDrawList* drawlist, AnnotationGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID) = 0;

			/*
			* Retrieve the internal annotation gui context data.
			*/
			inline static AnnotationGuiCtxInternal& GetInternalCtx(AnnotationGuiCtx& ctx)
			{
				return ctx.internal;
			}

		protected:


			/*
			* Calculates the total number of visible milliseconds in the annotation tool.
			* @param[in] ctx			Annotation context for the current layer.
			* @param[in] width			Content area width.
			* @returns					The number of milliseconds visible in the timeline.
			*/
			inline int32 GetVisibleMilliseconds(AnnotationGuiCtx& ctx, float32 width)
			{
				return int32(float32(ctx.maxPts - ctx.minPts) * (ctx.internal.scrollBarWidth / width));
			}

			/*
			* Compute the presentation timestamp for the first pixel in the layer.
			* @param[in] ctx			Annotation context for the current layer.
			* @param[in] width			Content area width.
			* @returns					The presentation timestamp for the first pixel in milliseconds.
			*/
			inline int32 GetPresentatonTimeOffset(AnnotationGuiCtx& ctx, float32 width)
			{
				return int32(ctx.internal.scrollBarOffset * float32(ctx.maxPts - ctx.minPts) / width);
			}
		};


	}; // End of namespace ImGuiEx.

}; // End of namespace app.

