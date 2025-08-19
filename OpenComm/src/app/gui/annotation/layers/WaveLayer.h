#pragma once
#include "app/gui/annotation/AnnotationGuiLayer.h"


namespace app
{

	namespace ImGuiEx
	{

		struct WaveLayer : public AnnotationGuiLayer
		{


			WaveLayer();


			/*
			* Draw commands for drawing the GUI for this layer.
			*/
			void DrawGui(ImDrawList* drawlist, AnnotationGuiCtx& ctx) override;

			/*
			* Callback function for when the user interacted with the gui.
			* @param[in] ctx					GUI context.
			* @returns							True if the function "consumes" the interaction.
			*/
			bool OnInteraction(AnnotationGuiCtx& ctx) override;

		};



	}; // End of namespace ImGuiEx.

}; // End of namespace app.
