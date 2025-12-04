#pragma once
#include "types.h"
#include "version.h"
#include "app/gui/GuiStyle.h"

#include <nlohmann/json.hpp>
using nlohmann::json;

#include "app/AI/LLM/llama/LLamaConfig.h"
#include "app/AI/LLM/gemini/GeminiConfig.h"

#define APP_NAME "OpenComm"

namespace app
{
	/*
	* Used to discriminate between AI clients to use.
	*/
	enum class LLMBackend
	{
		LLaMa,
		Gemini,
		LLMBackend_SIZE
	};

	NLOHMANN_JSON_SERIALIZE_ENUM(LLMBackend,
		{
			{LLMBackend::LLaMa, "LLaMa"},
			{LLMBackend::Gemini,  "Gemini"}
		});

	inline string LLMBackendToString(const LLMBackend& backend)
	{
		return json(backend).get<string>();
	};
	

	inline LLMBackend StringToLLMBackend(const string& s)
	{
		return json(s).get<LLMBackend>();
	};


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


		// Audio config.
		/*
		* Name of the audio device used for playback. 
		* Whenever left empty, the default output is
		* used.
		*/
		string audioDeviceName;

		// Python configuration.
		/*
		* Path where we may find the Python .dlls on the user's device.
		* Leave empty whenever Python was added to the system path.
		*/
		string pythonHome;

		// LLM Config.
		LLMBackend llmBackend;

		// Automatically saving LLM Chats.
		bool autoSaveChat = true;

		// LLaMa.cpp configuration.
		LLamaConfig llamaConfig;

		// Gemini configuration.
		GeminiConfig geminiConfig;


		// IO.
		/*
		* Retrieve the current date-time as string:
		* Format:  dd-MM-yyyy_hh-mm-ss, for example
		*		  07-Dec-2025_14-22-49.
		*/
		static string GetCurrentDateTime();
		/*
		* Retrieve the default save path where data is being stored.
		*/
		static string GetDefaultSavePath();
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
		NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(Config, version, guiStyle, audioDeviceName, pythonHome, llmBackend, autoSaveChat, llamaConfig, geminiConfig)
			
	};


}; // End of namespace app.