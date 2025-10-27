#pragma once
#include "types.h"
#include "OpenAIConfig.h"
#include "app/AI/LLM/LLM.h"

namespace app
{

	class OpenAIBackend : public LLM
	{

	public:

		/*
		* Retrieve whether an inference is currently running.
		*/
		bool InferenceActive() override;

		/*
		* Process a prompt in a non-blocking way. Each time new tokens become available, they
		* are returned through the callback function. If an inference is already running, the
		* function returns without executing.
		* @param[in] prompt					User prompt.
		* @param[in] callback				Callback function taking the new characters and user data as input.
		* @param[in] onFinish				Callback when the model finishes processing the prompt.
		* @param[in] data					User data passed to the callback. Typically calling object.
		*/
		void Prompt(string prompt, std::function<void(string, void*)> callback, void* data) override;



	}; // End of class OpenAIBackend.

}; // End of namespace app.