#pragma once
#include "types.h"
#include <vector>
#include "app/gui/annotation/AnnotationGuiLayer.h"


namespace app
{

	namespace ImGuiEx
	{

		struct TimespanAnnotationLayer : public AnnotationGuiLayer
		{

			TimespanAnnotationLayer();


		protected:

			/*
			* Draw commands for drawing the GUI for this layer.
			*/
			void DrawGuiInternal(ImDrawList* drawlist, AnnotationGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID) override;


		};



	}; // End of namespace ImGuiEx.

}; // End of namespace app.