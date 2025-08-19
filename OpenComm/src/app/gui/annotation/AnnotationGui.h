#pragma once
#include "types.h"
#include "AnnotationGuiContext.h"
#include "AnnotationGuiLayer.h"
#include <vector>

namespace app
{

	namespace ImGuiEx
	{

		/*
		* Setup the GUI window and context for the annotation gui layers. Note that any 
		* call to BeginAnnotationGui() should be followed up with EndAnnotationGui(), 
		* when succeeded.
		* @param[in] ctx			Annotation gui context for communication between layers and actors.
		* @returns					True if successfully created window.
		*/
		bool BeginAnnotationGui(AnnotationGuiCtx& ctx);
		/*
		* Finalizes the annotation gui window and processes any user interactions made.
		* @param[in] ctx			Annotation gui context for communication between layers and actors.
		*/
		void EndAnnotationGui(AnnotationGuiCtx& ctx);

		/*
		* Construct the actor gui based on the layers for the actor.
		* @param[in] ctx			Annotation gui context for communication between layers and actors.
		* @param[in] layers			Layers that should be included in the gui.
		* @returns					True if successfully constructed GUI.
		*/
		bool ConstructActorGui(AnnotationGuiCtx& ctx, std::vector<std::unique_ptr<ImGuiEx::AnnotationGuiLayer>>& layers);


		

	}; // End of namespace ImGuiEx.

}; // End of namespace app.