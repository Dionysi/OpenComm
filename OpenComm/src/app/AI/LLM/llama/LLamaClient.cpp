#include "LLamaClient.h"
#include "LLamaBackendSelecter.h"
#include "core/error/Assert.h"
#include "core/error/FatalError.h"
#include "core/debug/Log.h"
#include "OpenComm.h"

#include "app/utilities/StringUtils.h"
#include "app/utilities/FileDialogUtils.h"

#include <thread>

namespace app
{


	LLamaClient::LLamaClient(std::unique_ptr<LLamaLib> lib, llama_model* model, llama_context* context, const llama_vocab* vocab)
		: m_Lib(std::move(lib)), m_Model(model), m_Context(context), m_Vocab(vocab)
	{
	}
	
	std::unique_ptr<LLMClient> LLamaClient::Create()
	{
		LLamaConfig& config = OpenComm::Config().llamaConfig;

		// Retrieve the available backends for LLaMa.
		std::vector<LLamaBackend> backends = LLamaBackendSelecter::AvailableBackends();
		// Make sure we always have at least one available backend.
		// Should always succeed as we may always use the CPU backend.
		ASSERT_RELEASE(backends.size() > 0);

		// Load backend from global project settings.
		LLamaBackend backend = config.backend;

		// Check if backend is available on the device.
		if (std::find(backends.begin(), backends.end(), backend) == backends.end())
		{
			// Set default if not found.
			backend = backends[0];
		}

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

		// Load from global config.
		if (config.modelpath.empty())
		{
			if (FileDialogUtils::SelectSingleFileDialog(config.modelpath, "Model", { "*.gguf" }))
			{
				OpenComm::Config().SaveToDisk();
			}
			else
			{
				return nullptr;
			}
		}

		// Model runs on CPU.
		if (backend == LLamaBackend::CPU)
		{
			mp.n_gpu_layers = 0;

			model = lib->p_load_model_from_file(config.modelpath.c_str(), mp);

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

				model = lib->p_load_model_from_file(config.modelpath.c_str(), mp);

				// Unable to make the number of layers smaller.
				if (nGpuLayers == 0) break;

				// Half the number of layers to try in the next step.
				nGpuLayers = nGpuLayers >> 1;
			}
		}
		else if (backend == LLamaBackend::CUDA)
		{
			model = lib->p_load_model_from_file(config.modelpath.c_str(), mp);
		}

		if (!model) return nullptr;

		// Create context.
		llama_context_params cp = lib->p_context_default_params();
		cp.n_ctx = config.maxContextTokens;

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

		// Set the number of threads.
		if (backend == LLamaBackend::CPU)
		{
			lib->p_set_n_threads(context, std::thread::hardware_concurrency(), std::thread::hardware_concurrency());
		}

		// Everything is setup properly. Initialize LLama object and return.
		return std::unique_ptr<LLamaClient>(new LLamaClient(std::move(lib), model, context, vocab));
	}

	LLamaClient::~LLamaClient()
	{
		m_Lib->p_free(m_Context);
		m_Lib->p_free_model(m_Model);
	}

	bool LLamaClient::InferenceActive()
	{
		// Check if we can lock the mutex.
		bool locked = m_Mutex.try_lock();

		// If we succeeded to lock the mutex we should unlock it.
		if (locked) m_Mutex.unlock();

		// On success, no inference was currently active.
		return !locked;
	}

	bool LLamaClient::Prompt(string prompt, std::function<void(string, void*)> callback, void* data)
	{	
		// If we cannot claim the mutex, an inference is currently already running.
		if (!m_Mutex.try_lock())
		{
			core::Debug::Log("[LLamaClient::Prompt] Inference already active.");
			return false;
		}

		std::thread inference
		(
			[](LLamaClient* llama, string prompt, std::function<void(string, void*)> callback, void* data)
			{
				// Load config from global properties.
				const LLamaConfig& config = OpenComm::Config().llamaConfig;

				// Format prompt if available.
				if (!config.turnFormat.empty())
				{
					prompt = StringUtils::Format(config.turnFormat, prompt.c_str());
				}

				// Calculate how many tokens we may prepend to the context.
				int32 nCtx = llama->m_Lib->p_n_ctx(llama->m_Context);

				llama_memory_t mem = llama->m_Lib->p_get_memory(llama->m_Context);
				llama_pos pmin = llama->m_Lib->p_memory_seq_pos_min(mem, 0);
				llama_pos pmax = llama->m_Lib->p_memory_seq_pos_max(mem, 0);

				bool addBos = pmin < 0 || pmax < 0;			// Add special start of prompt token.
				bool allowSpecial = true;					// Allow for special formatting tokens.


				// Tokenize prompt that we are going to append to the chat tokens.
				const int32 nPromptTokens = -llama->m_Lib->p_tokenize(llama->m_Vocab, prompt.c_str(), (int32)prompt.size(), nullptr, 0, addBos, allowSpecial);
				if (nPromptTokens < 0)
				{
					llama->m_Mutex.unlock();
					return;
				}

				std::vector<llama_token> tokens(nPromptTokens);
				llama->m_Lib->p_tokenize(llama->m_Vocab, prompt.c_str(), prompt.size(), tokens.data(), nPromptTokens, addBos, allowSpecial);

				
				// Check for kv slot overflow.
				int32 kvsize = (pmax - pmin) + nPromptTokens + config.maxResponseTokens;

				if (kvsize - llama->m_TokenGuard > nCtx)
				{
					// Check for the maximum number of tokens to keep.
					int32 keep = std::max(nCtx - (nPromptTokens + static_cast<int32>(config.maxResponseTokens) + llama->m_TokenGuard), 0);
					
					// Clear memory.
					if (!llama->m_Lib->p_memory_seq_rm(mem, 0, pmin, pmax - keep))
					{
						core::Debug::Log("[LLamaClient::PromptNonBlocking] p_memory_seq_rm(mem, 0, %d, %d) failed to clear memory.\npmin: %d, pmax: %d, keep: %d", pmin, pmax - keep, pmin, pmax, keep);
					}
				}



				// Prefill.
				llama_batch batch = llama->m_Lib->p_batch_get_one(tokens.data(), (int32)tokens.size());
				int32 r_p_decode = llama->m_Lib->p_decode(llama->m_Context, batch);
				if (r_p_decode != 0)
				{
					string msg;
					switch (r_p_decode)
					{
					case 1:
						msg = string("Could not find a KV slot for the batch (try reducing the size of the batch or increase the context).");
						break;
					case 2:
						msg = string("Aborted (processed ubatches will remain in the context's memory).");
						break;
					case -1:
						msg = string("Invalid input batch.");
						break;
					default:
						msg = string("Fatal error (processed ubatches will remain in the context's memory.");
						break;
					}
					string fullErrorMessage(StringUtils::Format("[LLamaClient::PromptNonBlocking] p_decode(context, batch) failed with code %d\n%s", r_p_decode, msg.c_str()));
					core::Debug::Log(fullErrorMessage.c_str());

					callback(fullErrorMessage, data);

					llama->m_Mutex.unlock();
					return;
				}

				SamplerConfig cnfg{};
				cnfg.seed = config.seed;
				cnfg.temperature = config.temperature;
				cnfg.top_k = config.top_k;
				cnfg.top_p = config.top_p;
				cnfg.min_p = config.min_p;
				cnfg.repeat_penalty = config.repeatPenalty;
				cnfg.repeat_last_n = config.repeatLastN;

				LLamaSampler sampler(cnfg);

				// Generate.
				const int32 maxNew = config.maxResponseTokens;

				string output;
				output.reserve(prompt.size() + maxNew * 4);

				// history for repeat penalty
				std::vector<llama_token> recent;

				recent.reserve((size_t)cnfg.repeat_last_n + tokens.size());
				recent.insert(recent.end(), tokens.begin(), tokens.end());


				// incremental detokenization of the delta (preserves spaces properly)
				std::vector<llama_token> generated;
				int32 flushed = 0;
				
				auto flush_delta = [&]() 
					{
					const bool remove_special = true;		// strip BOS/EOS if configured
					const bool unparse_special = true;		// keep <end_of_turn> so we can stop on it
					int32 count = (int32)(generated.size() - flushed);

					if (count <= 0) return;

					int32 need = llama->m_Lib->p_detokenize(llama->m_Vocab, generated.data() + flushed, count,
						nullptr, 0, remove_special, unparse_special);
					if (need < 0) need = -need;

					string buf((uint64)need, '\0');
					int32 wrote = llama->m_Lib->p_detokenize(llama->m_Vocab, generated.data() + flushed, count,
						buf.data(), need, remove_special, unparse_special);

					if (wrote > 0)
					{
						buf.resize(wrote);
						flushed = (int32)generated.size();

						// Pass buffer to callback.
						callback(buf, data);
					}
					};


				// Generation loop (add tokens to generated, then flush)
				string stop = config.endOfTurnToken;
				for (int32 t = 0; t < config.maxResponseTokens; t++) 
				{
					const float32* logits = llama->m_Lib->p_get_logits(llama->m_Context);
					if (!logits)
					{
						break;
					}

					llama_token token = sampler(logits, recent, llama->m_Vocab, llama->m_Lib.get());
					if (llama->m_Lib->p_token_is_eog && llama->m_Lib->p_token_is_eog(llama->m_Vocab, token))
					{
						break;
					}

					if (!(llama->m_Lib->p_token_is_control && llama->m_Lib->p_token_is_control(llama->m_Vocab, token))) 
					{
						generated.push_back(token);
						flush_delta();
					}

					recent.push_back(token);
					if ((int32)recent.size() > cnfg.repeat_last_n) 
					{
						recent.erase(recent.begin(), recent.begin() + (recent.size() - cnfg.repeat_last_n));
					}

					llama_batch step = llama->m_Lib->p_batch_get_one(&token, 1);
					if (llama->m_Lib->p_decode(llama->m_Context, step) != 0)
					{
						break;
					}
				}

				llama->m_Mutex.unlock();
			},
			this, prompt, callback, data
		); // End of std::thread inference.

		// Detach the thread such that it runs even after it goes out-of-scope.
		inference.detach();

		return true;

	}

	void LLamaClient::ClearChat()
	{
		// Clear the cache.
		llama_memory_t mem = m_Lib->p_get_memory(m_Context);
		llama_pos pmin = m_Lib->p_memory_seq_pos_min(mem, 0);
		llama_pos pmax = m_Lib->p_memory_seq_pos_max(mem, 0);
		m_Lib->p_memory_seq_rm(mem, 0, pmin, pmax);
	}



}; // End of namespace app.