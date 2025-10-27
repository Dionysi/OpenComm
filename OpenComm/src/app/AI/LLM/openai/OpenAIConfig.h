#pragma once
#include "types.h"
#include "nlohmann/json.hpp"

namespace app
{

	struct OpenAIConfig
	{

		string apiKey;
		string model = string("gpt-4.1-mini");
		string baseUrl = string("https://api.openai.com/v1");
		int32 timeoutSec = 60;

		NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(OpenAIConfig, apiKey, model, baseUrl, timeoutSec)

	}; // End of struct OpenAIConfig.

}; // End of namespace app.