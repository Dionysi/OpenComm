#pragma once
#include <functional>
#include "app/project/OCMProject.h"
#include "app/gui/annotation/timeline/TimelineGuiContext.h"

namespace app
{

	namespace ImGuiEx
	{

		struct AnnotationOverviewParams
		{
			/*
			* Callback function for when the user changes the label of an item.
			* @param[in]			Identifier for the corresponding item.
			* @param[in]			Selected label.
			*/
			std::function<void(ObjectIdentifier, string)> onItemLabelChanged;
			/*
			* Callback function for when the user deletes an item through the GUI interface.
			* @param[in]			Identifier for the corresponding item.
			*/
			std::function<void(ObjectIdentifier)> onItemDelete;
			/*
			* Callback function for when the user deselects an item.
			*/
			std::function<void(ObjectIdentifier)> onItemDeselect;
			/*
			* Callback function for when the user changes the description of an item.
			* @param[in]			Identifier for the corresponding item.
			* @param[in]			New description text.
			*/
			std::function<void(ObjectIdentifier, string)> onItemDescriptionChanged;

		}; // End of struct TimelineOverviewParams.


		void CreateAnnotationOverviewGui(AnnotationOverviewParams& params, TimelineGuiCtx& ctx, const OCMProject& project);


	}; // End of namespace ImGuiEx.

}; // End of namespace app.