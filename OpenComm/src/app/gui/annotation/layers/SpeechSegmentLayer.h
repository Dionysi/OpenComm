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

		struct SpeechSegmentLayerParams
		{

			/*
			* Indicates if we should always display the speech segment text.
			*/
			bool alwaysDisplaySegmentText;

			/*
			* Reference to the segments that are being rendered by the GUI.
			*/
			const std::vector<SpeechSegment>* segments;

			/*
			* Callback function for when one of the segments is being resized or moved.
			* @param[in]				Identifier for querying for the rigth segment.
			* @param[in]				New segment start in ms.
			* @param[in]				New segment end in ms.
			*/
			std::function<void(ObjectIdentifier, int64, int64)> onSegmentChange;
			/*
			* Callback function for whenever the user stops interacting with any of
			* the segments. This callback function may be used to commit any of the
			* changes to the OCMProject.
			* @param[in]				Identifier for querying for the rigth segment.
			* @param[in]				New segment start in ms.
			* @param[in]				New segment end in ms.
			*/
			std::function<void(ObjectIdentifier, int64, int64)> onSegmentChangeEnd;
		};

		struct SpeechSegmentLayer : public AnnotationGuiLayer
		{

			SpeechSegmentLayerParams params;

			/*
			* Initializes the struct with the required parameters.
			*/
			SpeechSegmentLayer(SpeechSegmentLayerParams params);


		protected:

			/*
			* Draw commands for drawing the GUI for this layer.
			*/
			void DrawGuiInternal(ImDrawList* drawlist, AnnotationGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, uint64 offset) override;


		};



	}; // End of namespace ImGuiEx.

}; // End of namespace app.