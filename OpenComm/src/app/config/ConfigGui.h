#pragma once
#include "types.h"
#include "Config.h"

namespace app
{

	namespace ImGuiEx
	{
		/*
		* Creates the GUI window for adjusting the configuration properties.
		* Automatically saves the global config state to disk upon change. 
		* Whenever the user interacts with any of the config values, the system
		* is updated accordingly.
		*/
		void CreateConfigGui(bool* open = nullptr);

	}; // End of namespace ImGuiEx.

}; // End of namespace app.