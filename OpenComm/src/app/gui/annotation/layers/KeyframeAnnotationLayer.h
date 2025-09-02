#pragma once
#include "types.h"
#include <vector>
#include <functional>
#include "app/project/OCMProjectData.h"
#include "app/gui/annotation/AnnotationGuiLayer.h"


namespace app
{

	namespace ImGuiEx
	{

		struct KeyframeAnnotationLayerParams
		{

			/*
			* Reference to the annotations that are being rendered by the GUI.
			*/
			const std::vector<KeyframeAnnotation>* annotations;

			/*
			* Callback function for when one of the annotations is being resized or moved.
			* @param[in]				Identifier for querying for the rigth annotation.
			* @param[in]				New annotation pts in ms.
			*/
			std::function<void(ObjectIdentifier, int64)> onAnnotationChange;
		};

		struct KeyframeAnnotationLayer : public AnnotationGuiLayer
		{

			KeyframeAnnotationLayerParams params;

			/*
			* Initializes the struct with the required parameters.
			*/
			KeyframeAnnotationLayer(KeyframeAnnotationLayerParams params);


		protected:

			/*
			* Draw commands for drawing the GUI for this layer.
			*/
			void DrawGuiInternal(ImDrawList* drawlist, AnnotationGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, uint64 offset) override;


		};



	}; // End of namespace ImGuiEx.

}; // End of namespace app.