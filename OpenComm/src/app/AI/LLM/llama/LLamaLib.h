#pragma once
#include "types.h"
#ifdef _WIN32
#include <Windows.h>
#endif
#include <llama.cpp/LLama.h>
#include "LLamaBackendSelecter.h"

namespace app
{

	struct LLamaLib
	{
#ifdef _WIN32
		HMODULE module = nullptr;


		decltype(&llama_backend_init)                 p_backend_init;
		decltype(&llama_backend_free)                 p_backend_free;
		decltype(&llama_model_default_params)         p_model_default_params;
		decltype(&llama_load_model_from_file)         p_load_model_from_file;
		decltype(&llama_free_model)                   p_free_model;
		decltype(&llama_context_default_params)       p_context_default_params;
		decltype(&llama_new_context_with_model)       p_new_context_with_model;
		decltype(&llama_free)                         p_free;
		decltype(&llama_tokenize)                     p_tokenize;
		decltype(&llama_decode)                       p_decode;
		decltype(&llama_get_logits)                   p_get_logits;
		decltype(&llama_model_get_vocab)              p_model_get_vocab;
		decltype(&llama_vocab_n_tokens)               p_vocab_n_tokens;
		decltype(&llama_token_to_piece)               p_token_to_piece;
		decltype(&llama_token_eos)                    p_token_eos;
		decltype(&llama_log_set)                      p_log_set;
		decltype(&llama_token_is_eog)                 p_token_is_eog;
		decltype(&llama_token_is_control)             p_token_is_control;
		decltype(&llama_detokenize)                   p_detokenize;

		decltype(&llama_batch_get_one)                p_batch_get_one;
		decltype(&llama_sampler_sample)               p_sampler_sample;
		decltype(&llama_vocab_is_eog)                 p_vocab_is_eog;
		decltype(&llama_sampler_init_greedy)          p_sampler_init_greedy;
		
		decltype(&llama_n_ctx)						  p_n_ctx;
		decltype(&llama_get_memory)					  p_get_memory;
		decltype(&llama_memory_seq_rm)				  p_memory_seq_rm;

		decltype(&llama_set_n_threads)			      p_set_n_threads;

		decltype(&llama_memory_seq_pos_min)			  p_memory_seq_pos_min;
		decltype(&llama_memory_seq_pos_max)			  p_memory_seq_pos_max;

		/*
		* Resolve a function address from a loaded module; throws if the symbol is absent.
		* @param[in] m          Handle to a loaded module returned by LoadLibrary/LoadLibraryEx.
		* @param[in] s          Null-terminated ANSI symbol name to look up (as exported by the DLL).
		* @returns              The resolved function pointer (FARPROC) for the requested symbol.
		*/
		static FARPROC sym(HMODULE m, const char* s);

		/*
		* Construct a loader for the llama runtime: loads the specified DLL and binds required API symbols; throws on failure.
		* @param[in] dllPath					Absolute or relative path to the target llama.dll to load.
		*/
		explicit LLamaLib(LLamaBackend backend);

		~LLamaLib();


	private:

		/*
		* Retrieve window's last error message.
		*/
		std::wstring GetWindowsErrorMessage(DWORD& error);

		std::wstring Join(const std::wstring& a, const std::wstring& b);

		/*
		* Retrieve the environment variable.
		*/
		std::wstring GetEnvW(std::wstring name);
		/*
		* Query CUDA's installation directory from the Window's registry.
		*/
		std::wstring QueryCudaDirFromRegistry();
		/*
		* Query the cuda directory from the environment variables.
		*/
		std::wstring QueryCudaDirFromPath();
		/*
		* Query's the CUDA installation directory.
		*/
		std::wstring QueryCudaDir();

		/*
		* Load dll. Terminates application on faillure.
		*/
		void MustLoad(std::wstring lib);

		/*
		* Link the cuda runtime dlls. Call once before loading the CUDA backend.
		*/
		void SetupCudaRuntimeResolution(const std::wstring& cudaBackendDir);

		/*
		* Configures where the system searches for dll files.
		*/
		void EnableSafeDllSearchAndAdd(const std::wstring& dir);

#endif
	};

};
