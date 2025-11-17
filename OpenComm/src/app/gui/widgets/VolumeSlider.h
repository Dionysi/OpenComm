#pragma once
#include "types.h"


#include <ImGui\imgui.h>

namespace app
{

	namespace ImGuiEx
	{
		/*
		* Constructs a custom slider widget without a label.
		* @param[in] v								Volume value.
		* @param[in] min							Minimum GetVolume level.
		* @param[in] max							Maximum GetVolume level. 
		* @param[in] defaultValue					Default GetVolume level used for resetting when clicking label.
		* @param[out] finishedInteraction			Indicates if the user stopped interacting with the slider.
		* @param[in, optional] size					Slider size. By default available content width.
		* @param[in, optional] GetMuted				When set to true, draws the slider with "disabled" colors. 
		*											User interaction is still enabled.
		* @returns									True whenever the user interacts with the widget.
		*/
		bool VolumeSlider(float32& v, float32 min, float32 max, float32 defaultValue, bool& finishedInteraction, ImVec2 size = ImVec2{ 0.0f, 0.0f }, bool muted = false);

	}; // End of namespace ImGuiEx.

}; // End of namespace app. 