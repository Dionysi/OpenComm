#pragma once
#include "types.h"
#include "version.h"

#include "nlohmann/json.hpp"
using nlohmann::json;


namespace app
{

	struct GeminiConfig
	{
		/*
		* Name of the gemini model for running inference.
		*/
		string modelName = string("gemini-2.0-flash");
		/*
		* Personal API key. Never ship with software!
		*/
		string apiKey;
		/*
		* Maximum number of previous turns that are appended to the latest prompt request.
		*/
		int32 maxTurnHistory = 8;

		/*
		* REST API base url.
		*/
		string baseUrl = string("https://generativelanguage.googleapis.com/v1");
		/*
		* Request timeout in seconds.
		*/
		int32 timeoutSec = 60;
		/*
		* User name.
		*/
		string userAgent = "OpenComm/" OCM_VERSION_STR_NSTOP;

		/*
		* Softens/sharpens logits [0, 2]
		* T < 1 sharpens: increases gaps between token probabilities, more deterministic.
		* T > 1 softens: flattens probabilities, more randomness.
		* T = 0 = greedy (always pick argmax; no sampling).
		*/
		float32 temperature = 0.7f;
		/*
		* Nucleus sampling; keep smallest set whose cumulative prob ≤ p; 1 disables [0, 1].
		*/
		float32 topP = 0.95f;
		/*
		* Keep only the k highest-logit tokens before sampling; 0 disables.
		* Lower k = safer, less diverse.
		*/
		int32 topK = 40;
		/*
		* Maximum number of tokens generated per prompt. 
		* Server may cap this value.
		*/
		int32 maxOutputTokens = 1024;

		NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(GeminiConfig, modelName, apiKey, maxTurnHistory, baseUrl, timeoutSec, userAgent, temperature, topP, topK, maxOutputTokens)
	};


}; // End of namespace app.