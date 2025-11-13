#pragma once
#include "types.h"
#include <functional>
#include <mutex>

namespace app
{

	/*
	* Represents a back-end with default calls for a large language model.
	*/
	class LLMClient
	{

	protected:

		/*
		* Used for synchronization and background processing.
		*/
		std::mutex m_Mutex;

	public:

		/*
		* Check if an inference is currently active.
		*/
		virtual bool InferenceActive() = 0;
		/*
		* Send a prompt to the LLM for inference.
		* @param[in] prompt					User prompt.
		* @param[in] callback				Callback function that is called whenever part of the result is returned.
		* @param[in] data					User defined data passed to the callback function. Typically the calling object.
		* @returns							True if prompt is send for processing.
		*/
		virtual bool Prompt(string prompt, std::function<void(string, void*)> callback, void* data) = 0;
		/*
		* Clears all previous chat messages and resets the state.
		*/
		virtual void ClearChat() = 0;
	};



}; // End of namespace app.