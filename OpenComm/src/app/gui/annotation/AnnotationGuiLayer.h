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
			* Callback function for when the user interacted with the gui.
			* @param[in] ctx					GUI context.
			* @returns							True if the function "consumes" the interaction.
			*/
			virtual bool OnInteraction(AnnotationGuiCtx& ctx) = 0;

		protected:

			/*
			* Retrieve the internal annotation gui context data.
			*/
			inline AnnotationGuiCtxInternal& GetInternalCtx(AnnotationGuiCtx& ctx)
			{
				return ctx.internal;
			}

			/*
			* Calculates the total number of visible milliseconds in the annotation tool.
			* @param[in] ctx			Annotation context for the current layer.
			* @param[in] width			Content area width.
			* @returns					The number of milliseconds visible in the timeline.
			*/
			inline float32 GetVisibleMilliseconds(AnnotationGuiCtx& ctx, float32 width)
			{
				return (ctx.maxPts - ctx.minPts) * (ctx.internal.scrollBarWidth / width);
			}
		};


	}; // End of namespace ImGuiEx.

}; // End of namespace app.

