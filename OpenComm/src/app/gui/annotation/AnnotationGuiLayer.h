#pragma once
#include "types.h"
#include <ImGui/imgui.h>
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
			*/
			virtual void DrawGui(ImDrawList* drawlist, AnnotationGuiCtx& ctx) = 0;

			/*
			* Callback function for when the user interacted with the gui.
			* @param[in] ctx					GUI context.
			* @returns							True if the function "consumes" the interaction.
			*/
			virtual bool OnInteraction(AnnotationGuiCtx& ctx) = 0;
		};


	}; // End of namespace ImGuiEx.

}; // End of namespace app.

