#include "LLama.h"
#include "LLamaBackendSelecter.h"
#include "core/error/Assert.h"
#include "core/error/FatalError.h"
#include "core/debug/Log.h"
#include "LLamaSampler.h"


namespace app
{


	LLama::LLama(std::unique_ptr<LLamaLib> lib, llama_model* model, llama_context* context, const llama_vocab* vocab)
		: m_Lib(std::move(lib)), m_Model(model), m_Context(context), m_Vocab(vocab)
	{
	}

	std::unique_ptr<LLama> LLama::Create()
	{
		// Retrieve the available backends for LLaMa.
		std::vector<LLamaBackend> backends = LLamaBackendSelecter::AvailableBackends();
		// Make sure we always have at least one available backend.
		// Should always succeed as we may always use the CPU backend.
		ASSERT_RELEASE(backends.size() > 0);

		// TODO: load from global project settings.
		LLamaBackend backend = backends[0];
		// Load LLaMa library.
		std::unique_ptr<LLamaLib> lib = std::make_unique<LLamaLib>(backend);

#if 0
		lib->p_log_set([](ggml_log_level lvl, const char* msg, void*) { core::Debug::Log("[%d] %s", lvl, msg); }, nullptr);
#endif

		// Initialize the backend.
		lib->p_backend_init();

		// load model + create context
		llama_model_params mp = lib->p_model_default_params();
		llama_model* model = nullptr;

		// TODO: add to settings or browse.
		//std::string mpath = "C:\\Users\\Dionysis\\Documents\\models\\qwen2.5-0.5b-instruct-q4_k_m.gguf";
		std::string mpath = "C:\\Users\\Dionysis\\Documents\\models\\gemma-3-1b-it-q4_0.gguf";

		// Model runs on CPU.
		if (backend == LLamaBackend::CPU)
		{
			mp.n_gpu_layers = 0;

			model = lib->p_load_model_from_file(mpath.c_str(), mp);
		}
		// Find largest memory requirements for cpu memory. 
		else if (backend == LLamaBackend::VULKAN)
		{
			int32 nGpuLayers = 32;

			while (!model)
			{
				mp.n_gpu_layers = nGpuLayers;
				mp.split_mode = LLAMA_SPLIT_MODE_NONE;
				mp.tensor_split = nullptr;
				mp.devices = nullptr;

				model = lib->p_load_model_from_file(mpath.c_str(), mp);

				// Unable to make the number of layers smaller.
				if (nGpuLayers == 0) break;

				// Half the number of layers to try in the next step.
				nGpuLayers = nGpuLayers >> 1;
			}
		}
		else if (backend == LLamaBackend::CUDA)
		{
			model = lib->p_load_model_from_file(mpath.c_str(), mp);
		}

		if (!model) return nullptr;

		// Create context.
		llama_context_params cp = lib->p_context_default_params();
		cp.n_ctx = 4096;

		llama_context* context = lib->p_new_context_with_model(model, cp);
		if (!context)
		{
			lib->p_free_model(model);
			return nullptr;
		}

		const llama_vocab* vocab = lib->p_model_get_vocab(model);

		if (!vocab)
		{
			lib->p_free(context);
			lib->p_free_model(model);
			return nullptr;
		}


		// Everything is setup properly. Initialize LLama object and return.
		return std::unique_ptr<LLama>(new LLama(std::move(lib), model, context, vocab));
	}

	LLama::~LLama()
	{
		m_Lib->p_free(m_Context);
		m_Lib->p_free_model(m_Model);
	}


	string LLama::Prompt(string prompt)
	{
#if 0
		const int32 nPredict = 256;

		// Tokenize prompt.
		const int32 nPrompt = -m_Lib->p_tokenize(m_Vocab, prompt.c_str(), prompt.size(), nullptr, 0, true, true);
		std::vector<llama_token> pTokens(nPrompt);
		m_Lib->p_tokenize(m_Vocab, prompt.c_str(), prompt.size(), pTokens.data(), pTokens.size(), true, true);

		llama_batch batch = m_Lib->p_batch_get_one(pTokens.data(), pTokens.size());
		string out;

		for (int32 nPos = 0; nPos + batch.n_tokens < nPrompt + nPredict;)
		{
			m_Lib->p_decode(m_Context, batch);
			llama_sampler* sampler = m_Lib->p_sampler_init_greedy();
			llama_token new_token_id = m_Lib->p_sampler_sample(sampler, m_Context, -1);
			if (m_Lib->p_vocab_is_eog(m_Vocab, new_token_id)) break;

			char buf[128];
			int32 n = m_Lib->p_token_to_piece(m_Vocab, new_token_id, buf, sizeof(buf), 0, true);
			out.append(buf, n);

			batch = m_Lib->p_batch_get_one(&new_token_id, 1);
		}

		return out;
#else
		// Tokenize prompt.
		const int32 nPrompt = -m_Lib->p_tokenize(m_Vocab, prompt.c_str(), (int32)prompt.size(), nullptr, 0, true, true);
		if (nPrompt < 0) return string();

		std::vector<llama_token> tokens(nPrompt);
		m_Lib->p_tokenize(m_Vocab, prompt.c_str(), prompt.size(), tokens.data(), nPrompt, true, true);

		// Prefill.
		llama_batch batch = m_Lib->p_batch_get_one(tokens.data(), nPrompt);
		if (m_Lib->p_decode(m_Context, batch) != 0) return string();


		// TODO: load config from global properties.
		SamplerConfig cnfg{};
		cnfg.seed = 123456789u;
		cnfg.temperature = 0.7f;
		cnfg.top_k = 40;
		cnfg.top_p = 0.95f;
		cnfg.min_p = 0.05f;
		cnfg.repeat_penalty = 1.1f;
		cnfg.repeat_last_n = 64;

		LLamaSampler sampler(cnfg);


		// history for repeat penalty
		std::vector<llama_token> recent;
		int32 flushed = 0;                  // index of last flushed token

		recent.reserve((size_t)cnfg.repeat_last_n + tokens.size());
		recent.insert(recent.end(), tokens.begin(), tokens.end());


		// Generate.
		const int32 maxNew = 256; // TODO: load from project settings. 

		string output;
		output.reserve(prompt.size() + maxNew * 4);

		auto appendToken = [&](llama_token token)
			{
				// Optional: skip pure control/EOG tokens before detokenizing
				if (m_Lib->p_token_is_control && m_Lib->p_token_is_control(m_Vocab, token)) return 0;
				if (m_Lib->p_token_is_eog && m_Lib->p_token_is_eog(m_Vocab, token)) return 0;

				// Phase 1: size query, negative means "needed bytes"
				bool removeSpecial = true;
				bool unparseSpecial = false;
				int32 need = -m_Lib->p_detokenize(m_Vocab, &token, 1, nullptr, 0, removeSpecial, unparseSpecial);
				if (need == 0) return 0;            // nothing to write

				std::string buf(need, '\0');

				// Phase 2: write
				need = m_Lib->p_detokenize(m_Vocab, &token, 1, buf.data(), need, removeSpecial, unparseSpecial);
				output.append(buf.data(), need);
			};

		for (int32 i = 0; i < maxNew; i++)
		{
			const float32* logits = m_Lib->p_get_logits(m_Context);
			if (!logits)
			{
				break;
			}

			llama_token token = sampler(logits, recent, m_Vocab, m_Lib.get());
			if (m_Lib->p_vocab_is_eog && m_Lib->p_vocab_is_eog(m_Vocab, token))
			{
				break;
			}

			appendToken(token);

			recent.push_back(token);
			if ((int32)recent.size() > cnfg.repeat_last_n)
			{
				recent.erase(recent.begin(), recent.begin() + (recent.size() - cnfg.repeat_last_n));
			}

			// Step.
			llama_batch step = m_Lib->p_batch_get_one(&token, 1);
			if (m_Lib->p_decode(m_Context, step) != 0)
			{
				break;
			}
		}

		return output;
#endif
	}



}; // End of namespace app.