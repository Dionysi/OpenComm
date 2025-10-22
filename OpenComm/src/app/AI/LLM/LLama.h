#pragma once
#include "types.h"
#include "LLamaLib.h"
#include "LLamaSampler.h"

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
		* Initializes the LLama object with a properly initialized LLaMa library.
		*/
		LLama(std::unique_ptr<LLamaLib> lib, llama_model* model, llama_context* context, const llama_vocab* vocab);

		/*
		* Tokenizes the prompt. 
		* @returns					Empty container on faillure.
		*/
		std::vector<llama_token> Tokenize(string prompt);
		/*
		* Prefill batch. 
		* @param[in] tokens				Tokenized prompt.
		* @param[out] batch				Prefilled batch.
		* @returns						True on success.
		*/
		bool Prefill(std::vector<llama_token> tokens, llama_batch& batch);
		/*
		* Constructs the sampler from the global config settings.
		*/
		LLamaSampler SamplerFromConfig();

	public:

		static std::unique_ptr<LLama> Create();

		~LLama();

		/*
		* Prompt LLaMa and block until the full reply is computed.
		*/
		string Prompt(string prompt);

		/*
		* Process prompt in the background. Whenever part of the answer becomes available,
		* it is returned through the callback function.
		* @param[in] prompt				Promt for the llm.
		* @param[in] callback			Callback function, where the first parameter is the
		*								the new part of the solution, and the second parameter
		*								is any user-defined data; typically the calling object.
		*/
		void Prompt(string prompt, std::function<void(string, void*)> callback);

	};


}; // End of namespace app.