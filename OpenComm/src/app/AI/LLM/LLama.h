#pragma once
#include "types.h"
#include "LLamaLib.h"
#include "LLamaSampler.h"
#include <mutex>
#include <functional>

namespace app
{

	class LLama
	{
	private:

		llama_model* m_Model;
		llama_context* m_Context;
		const llama_vocab* m_Vocab;

		std::unique_ptr<LLamaLib> m_Lib = nullptr;

		/*
		* Used for thread synchronization/check if inference
		* is currently running.
		*/
		std::mutex m_Mutex;


		/*
		* Initializes the LLama object with a properly initialized LLaMa library.
		*/
		LLama(std::unique_ptr<LLamaLib> lib, llama_model* model, llama_context* context, const llama_vocab* vocab);

	public:

		static std::unique_ptr<LLama> Create();

		~LLama();

		/*
		* Retrieve whether an inference is currently running.
		*/
		bool InferenceActive();



		/*
		* Process a prompt in a non-blocking way. Each time new tokens become available, they 
		* are returned through the callback function. If an inference is already running, the
		* function returns without executing.
		* @param[in] prompt					User prompt.
		* @param[in] callback				Callback function taking the new characters and user data as input.
		* @param[in] onFinish				Callback when the model finishes processing the prompt.
		* @param[in] data					User data passed to the callback. Typically calling object.
		*/
		void Prompt(string prompt, std::function<void(string, void*)> callback, void* data);
	};


}; // End of namespace app.