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
			* Pointer to the container for the label colors.
			*/
			const std::map<string, uint32>* labelColors;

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
			/*
			* Callback function for when the user performs a bulk-selection action.
			*/
			std::function<void(std::vector<ObjectIdentifier>)> onBulkSelect;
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

		private:

			/*
			* Stores the bulk-selection through shift-click dragging.
			*/
			static std::map<uint32, std::vector<uint32>> s_BulkSelection;
			/*
			* Indicates if we are currently bulk-selecting annotations.
			*/
			static bool s_BulkSelecting;
			/*
			* Area that is being selected by the user.
			*/
			static ImVec2 s_SelectStart, s_SelectEnd;

			/*
			* Resets the bulk-selection data.
			*/
			void ResetBulkSelection();
			
			/*
			* Update the bulk selection for the layer. 
			* @param[in] actorID			Actor identifier.
			* @param[in] msPerPixel			Numer of milliseconds represented per pixel.
			* @param[in] offset				Display offset based on scroll and playback offset.
			* @param[in] bb					Content region.
			*/
			void UpdateBulkSelection(uint32 actorID, float32 msPerPixel, int64 offset, ImRect bb);
			/*
			* Handle user interaction for bulk selection.
			* @param[in] id					Window id.
			* @param[in] bb					Content are bb.
			*/
			void HandleBulkSelection(ImGuiID id, ImRect bb);


			/*
			* Flatten bulk selection to single list.
			*/
			static std::vector<ObjectIdentifier> FlattenSelection();

		}; // End of struct AnnotationOverlayLayer.



	}; // End of namespace ImGuiEx.

}; // End of namespace app.