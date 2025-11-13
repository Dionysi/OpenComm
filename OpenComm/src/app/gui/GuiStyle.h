#pragma once
#include "types.h"
#include <vector>
#include <nlohmann/json.hpp>

namespace app
{
	namespace ImGuiEx
	{
		/*
		* Represents the style color for the user interface. 
		* Default values equal the dark color profile.
		*/
		struct GuiStyleValues
		{
			int32 hueText = 140;
			int32 satText = 20;
			int32 valText = 235;

			int32 hueMain = 140;
			int32 satMain = 200;
			int32 valMain = 220;

			int32 hueArea = 140;
			int32 satArea = 255;
			int32 valArea = 65;

			int32 hueBack = 140;
			int32 satBack = 59;
			int32 valBack = 20;

			NLOHMANN_DEFINE_TYPE_INTRUSIVE(GuiStyleValues, hueText, satText, valText, hueMain, satMain, valMain, hueArea, satArea, valArea, hueBack, satBack, valBack)
		};


		/*
		* Display a window for selecting a style from a hue value.
		* @returns				True if user pressed button for setting the style variable.
		*/
		bool CreateHueStyleGui(GuiStyleValues& styleValues);
		/*
		* Set gui style colors from the style values.
		*/
		void SetStyleColors(const GuiStyleValues& styleValues);
		
		/*
		* Reset style values to dark mode and update gui values.
		*/
		void SetDarkMode(GuiStyleValues& styleValues);
		/*
		* Reset style values to light mode and update gui values.
		*/
		void SetLightMode(GuiStyleValues& styleValues);

		/*
		* Generate a palette of colors fitting with the current GUI style.
		*/
		std::vector<uint32> GeneratePalette(const GuiStyleValues& values);

	}; // End of namespace ImGuiEx.

}; // End of namespace app.