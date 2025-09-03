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

		struct TimeSpanAnnotationLayerParams
		{

			/*
			* Reference to the annotations that are being rendered by the GUI.
			*/
			const std::vector<TimespanAnnotation>* annotations;
			/*
			* Reference to the object identifiers.
			* Expected to be sorted on ObjectIdentifier::id.
			*/
			const std::vector<ObjectIdentifier>* selected;

			/*
			* Callback function for when one of the annotations is being resized or moved.
			* @param[in]				Identifier for querying for the rigth annotation.
			* @param[in]				New annotation start in ms.
			* @param[in]				New annotation end in ms.
			*/
			std::function<void(ObjectIdentifier, int64, int64)> onAnnotationChange;
			/*
			* Callback function for whenever the user stops interacting with any of 
			* the annotations. This callback function may be used to commit any of the
			* changes to the OCMProject.
			* @param[in]				Identifier for querying for the rigth annotation.
			* @param[in]				New annotation start in ms.
			* @param[in]				New annotation end in ms.
			*/
			std::function<void(ObjectIdentifier, int64, int64)> onAnnotationChangeEnd;
			/*
			* Callback function when the user presses (down + release) an annotation
			* while holding the left control button down.
			*/
			std::function<void(ObjectIdentifier)> onSelect;
		};

		struct TimespanAnnotationLayer : public AnnotationGuiLayer
		{

			TimeSpanAnnotationLayerParams params;

			/*
			* Initializes the struct with the required parameters.
			*/
			TimespanAnnotationLayer(TimeSpanAnnotationLayerParams params);


		protected:

			/*
			* Draw commands for drawing the GUI for this layer.
			*/
			void DrawGuiInternal(ImDrawList* drawlist, AnnotationGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, uint64 offset) override;


		};



	}; // End of namespace ImGuiEx.

}; // End of namespace app.