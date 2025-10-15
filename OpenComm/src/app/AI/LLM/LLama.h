#pragma once
#include "types.h"
#include "LLamaLib.h"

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


	public:

		static std::unique_ptr<LLama> Create();

		~LLama();

		/*
		* Prompt LLaMa and wait for the answer.
		*/
		string Prompt(string prompt);

	};


}; // End of namespace app.