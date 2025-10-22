#pragma once
#include "types.h"
#include "version.h"
#include "app/gui/GuiStyle.h"
#include <nlohmann/json.hpp>
#include "app/AI/LLM/LLamaBackendSelecter.h"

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

		/*
		* Path to the model that is used for inference.
		* Whenever this is left empty, the user is promped to
		* select a model from disk.
		*/
		string modelpath;
		/*
		* Compute device for solving inference.
		*/
		LLamaBackend backend = LLamaBackend::CPU;
		/*
		* Define a custom prompt format for specific models.
		* Use c-printf style formatting.
		*/
		string promptFormatting;
		/*
		* RNG seed for sampling; fixes reproducibility.
		*/
		uint64 seed = 123456789u;
		/*
		* Softens/sharpens logits.
		* T < 1 sharpens: increases gaps between token probabilities, more deterministic.
		* T > 1 softens: flattens probabilities, more randomness.
		* T = 0 = greedy (always pick argmax; no sampling).
		*/
		float32 temperature = 0.7f;
		/*
		* Keep only the k highest-logit tokens before sampling; 0 disables.
		* Lower k = safer, less diverse.
		*/
		uint32 top_k = 40;
		/*
		* Nucleus sampling; keep smallest set whose cumulative prob ≤ p; 1 disables.
		*/
		float32 top_p = 0.95f;
		/*
		* Discards any token with probability < min_p (after temperature, before/after top-k depending on your pipeline).
		* Useful to remove ultra-low-probability \"glitches\". 0.0 disables.
		*/
		float32 min_p = 0.05f;
		/*
		* Penalizes tokens that appeared recently to reduce loops.
		* Larger penalty, stronger anti-repetition.
		*/
		float32 repeatPenalty = 1.1f;
		/*
		* Size of the recent-history window (in tokens) used by the repeat penalty.
		Larger window = broader memory of what to avoid; 0 disables.
		*/
		uint32 repeatLastN = 64;
		/*
		* Upper bound on new tokens the model may generate after the prompt.
		*/
		uint32 max_new = 256;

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
		NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(Config, version, guiStyle, pythonHome, modelpath, backend, promptFormatting, seed, temperature, top_k, top_p, min_p, repeatPenalty, repeatLastN, max_new)
			
	};


}; // End of namespace app.