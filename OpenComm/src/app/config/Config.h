#pragma once
#include "types.h"
#include "version.h"
#include "app/gui/GuiStyle.h"
#include <nlohmann/json.hpp>
#include "app/AI/LLM/llama/LLamaConfig.h"

#define APP_NAME "OpenComm"

namespace app
{

	struct Config
	{
		// Initializes default config struct.
		Config();

		// Application versioning.

		string version;


		// GUI configuration.

		/*
		* GUI style colors.
		*/
		ImGuiEx::GuiStyleValues guiStyle;


		// Python configuration.

		/*
		* Path where we may find the Python .dlls on the user's device.
		* Leave empty whenever Python was added to the system path.
		*/
		string pythonHome;


		// LLaMa.cpp configuration.
		LLamaConfig llamaConfig;


		// IO.

		/*
		* This function can be called to create an empty config file if one does not exist.
		*/
		static void CreateDefault();

		/*
		* Loads the config file from disk from the user's app data folder.
		* Whenever no config file exists, it is created with default values.
		*/
		static Config LoadFromDisk();

		/*
		* Overwrites the config file with current data.
		* Fails if no config file exists.
		*/
		bool SaveToDisk();


		// Register for json serialization.
		NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(Config, version, guiStyle, pythonHome, llamaConfig)
			
	};


}; // End of namespace app.