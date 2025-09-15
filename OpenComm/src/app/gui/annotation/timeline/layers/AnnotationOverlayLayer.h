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

		struct AnnotationOverlayLayerParams
		{

			/*
			* Reference to the annotations that are being rendered by the GUI.
			*/
			const std::vector<Annotation>* annotations;
			/*
			* Reference to the object identifiers.
			* Expected to be sorted on ObjectIdentifier::id.
			*/
			const std::vector<ObjectIdentifier>* selected;

			/*
			* Callback function for when one of the annotations is being resized or moved.
			* @param[in]				Identifier for querying for the rigth annotation.
			* @param[in]				New annotation pts in ms.
			*/
			std::function<void(ObjectIdentifier, int64, int64)> onAnnotationChange;
			/*
			* Callback function for whenever the user stops interacting with any of
			* the annotations. This callback function may be used to commit any of the
			* changes to the OCMProject.
			* @param[in]				Identifier for querying for the rigth annotation.
			* @param[in]				New annotation pts in ms.
			*/
			std::function<void(ObjectIdentifier, int64, int64)> onAnnotationChangeEnd;
			/*
			* Callback function when the user presses (down + release) an annotation
			* while holding the left control button down.
			*/
			std::function<void(ObjectIdentifier)> onSelect;
		};

		struct AnnotationOverlayLayer : public TimelineGuiLayer
		{

			AnnotationOverlayLayerParams params;

			/*
			* Initializes the struct with the required parameters.
			*/
			AnnotationOverlayLayer(AnnotationOverlayLayerParams params);


		protected:

			/*
			* Used to determine whether the user moved while pressing down on an item.
			*/
			bool onHeldMoved = false;

			/*
			* Draw commands for drawing the GUI for this layer.
			*/
			void DrawGuiInternal(ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset) override;

			/*
			* Draw the GUI for an annotation that represents a period in time.
			*/
			void DrawTimespanAnnotation(const Annotation& annotation, ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset);
			/*
			* Draw the GUI for an annotation that represents a single point in time..
			*/
			void DrawKeyframeAnnotation(const Annotation& annotation, ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset);

		}; // End of struct AnnotationOverlayLayer.



	}; // End of namespace ImGuiEx.

}; // End of namespace app.