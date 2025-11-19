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

	bool LLamaClient::Prompt(string prompt, std::function<void(string, void*, bool)> callback, void* data)
	{
		// single-run guard
		if (!m_Mutex.try_lock())
		{
			core::Debug::Log("[LLamaClient::Prompt] Inference already active.");
			return false;
		}

		std::thread worker([](string prompt, std::function<void(string, void*, bool)> callback, void* data, LLamaClient* client)
			{
				// Configuration and prompt formatting.
				const LLamaConfig& config = OpenComm::Config().llamaConfig;

				string turn =
					config.turnStartUser + prompt +
					config.turnEndUser + config.turnStartModel;

				// context limits.
				int32 nCtx = client->m_Lib->p_n_ctx(client->m_Context);
				int32 nBatch = config.nBatch;

				// current KV state.
				llama_memory_t mem = client->m_Lib->p_get_memory(client->m_Context);
				llama_pos pmin = client->m_Lib->p_memory_seq_pos_min(mem, 0);
				llama_pos pmax = client->m_Lib->p_memory_seq_pos_max(mem, 0);

				// BOS only if KV empty.
				bool addBos = (pmin < 0 || pmax < 0);
				bool allowSpecial = true;

				// Tokenize the formatted turn.
				int32 nPromptTokens = -client->m_Lib->p_tokenize(client->m_Vocab, turn.c_str(), (int32)turn.size(),
					nullptr, 0, addBos, allowSpecial);
				if (nPromptTokens < 0)
				{
					client->m_Mutex.unlock();
					return false;
				}

				std::vector<llama_token> tokens((uint64)nPromptTokens);
				client->m_Lib->p_tokenize(client->m_Vocab, turn.c_str(), (int32)turn.size(),
					tokens.data(), nPromptTokens, addBos, allowSpecial);

				// Prefill in bounded chunks with sliding-window maintenance.
				const llama_pos pInf =
#ifdef LLAMA_POS_MAX
					LLAMA_POS_MAX;
#else
					- 1; // many builds accept -1 as "to the end".
#endif

				// Write position (next slot).
				int32 curPos = (pmin < 0 || pmax < 0) ? 0 : ((int32)pmax + 1);

				// Number of tokens to maintain in the cache.
				int32 nKeep = std::max(0, nCtx - (int32)client->m_TokenGuard);

				auto trimIfNeeded =
					[&]()
					{
						if (curPos < nCtx - 1) return;

						int32 drop = std::max(0, curPos + 1 - nKeep);
						if (drop <= 0) drop = std::max(1, nCtx / 8);

						// Remove prefix [0, drop)
						client->m_Lib->p_memory_seq_rm(mem, 0, 0, drop);

						// Shift tail [drop, +inf) by -drop
						llama_pos tailMax = client->m_Lib->p_memory_seq_pos_max(mem, 0);
						if (tailMax >= 0)
						{
							client->m_Lib->p_memory_seq_add(mem, 0, drop, (tailMax + 1), -drop);
						}
						else
						{
							client->m_Lib->p_memory_seq_add(mem, 0, drop, pInf, -drop);
						}

						curPos -= drop;
					};

				auto decodeChunk =
					[&](llama_token* src, int32 count) -> bool
					{
						// Ensure capacity in current window.
						int32 windowCap = (nCtx - 1) - curPos;
						if (windowCap <= 0)
						{
							trimIfNeeded();
							windowCap = (nCtx - 1) - curPos;
							if (windowCap <= 0) return false;
						}

						int32 step = std::min(count, std::min(nBatch, windowCap));

						llama_batch chunk = client->m_Lib->p_batch_get_one(src, step);
						int32 r = client->m_Lib->p_decode(client->m_Context, chunk);
						if (r != 0)
						{
							string msg;
							switch (r)
							{
							case 1:  msg = string("Could not find a KV slot for the batch."); break;
							case 2:  msg = string("Aborted; ubatches kept in memory."); break;
							case -1: msg = string("Invalid input batch."); break;
							default: msg = string("Fatal decode error; ubatches kept in memory."); break;
							}
							core::Debug::Log(("[LLamaClient::Prompt] Prefill decode failed (" + msg + ")").c_str());
							return false;
						}

						curPos += step;
						return step == count;
					};

				// Chunked prefill loop
				uint64 iTok = 0;
				while (iTok < tokens.size())
				{
					trimIfNeeded();

					int32 remain = (int32)((uint64)tokens.size() - iTok);
					int32 windowCap = (nCtx - 1) - curPos;
					if (windowCap <= 0)
					{
						int32 extra = std::max(1, nCtx / 8);

						client->m_Lib->p_memory_seq_rm(mem, 0, 0, extra);

						llama_pos tailMax = client->m_Lib->p_memory_seq_pos_max(mem, 0);
						if (tailMax >= 0)
						{
							client->m_Lib->p_memory_seq_add(mem, 0, extra, (tailMax + 1), -extra);
						}
						else
						{
							client->m_Lib->p_memory_seq_add(mem, 0, extra, pInf, -extra);
						}

						curPos -= extra;
						windowCap = (nCtx - 1) - curPos;
					}

					int32 step = std::min(remain, std::min(nBatch, windowCap));
					if (step <= 0)
					{
						core::Debug::Log("[LLamaClient::Prompt] No capacity left to prefill; reduce nKeep or increase n_ctx.");
						client->m_Mutex.unlock();
						return false;
					}

					if (!decodeChunk(tokens.data() + iTok, step))
					{
						client->m_Mutex.unlock();
						return false;
					}

					iTok += step;
				}

				// Streaming generation.
				SamplerConfig cnfg{};
				cnfg.seed = config.seed;
				cnfg.temperature = config.temperature;
				cnfg.top_k = config.top_k;
				cnfg.top_p = config.top_p;
				cnfg.min_p = config.min_p;
				cnfg.repeat_penalty = config.repeatPenalty;
				cnfg.repeat_last_n = config.repeatLastN;

				LLamaSampler sampler(cnfg);

				const int32 maxNew = config.maxResponseTokens;

				// Repeat-penalty history seeded with turn tokens (trim to last repeat_last_n).
				std::vector<llama_token> recent;
				recent.reserve((uint64)cnfg.repeat_last_n + tokens.size());
				recent.insert(recent.end(), tokens.begin(), tokens.end());

				if ((int32)recent.size() > cnfg.repeat_last_n)
				{
					recent.erase(recent.begin(), recent.begin() + ((int32)recent.size() - cnfg.repeat_last_n));
				}

				// Incremental detokenization buffer.
				std::vector<llama_token> generated;
				int32 flushed = 0;

				auto flushDelta =
					[&]()
					{
						int32 count = (int32)(generated.size() - flushed);
						if (count <= 0) return;

						const bool removeSpecial = true;
						const bool unparseSpecial = true;

						int32 need = client->m_Lib->p_detokenize(client->m_Vocab, generated.data() + flushed, count,
							nullptr, 0, removeSpecial, unparseSpecial);
						if (need < 0) need = -need;

						string buf((uint64)need, '\0');
						int32 wrote = client->m_Lib->p_detokenize(client->m_Vocab, generated.data() + flushed, count,
							buf.data(), need, removeSpecial, unparseSpecial);

						if (wrote > 0)
						{
							buf.resize((uint64)wrote);
							flushed = (int32)generated.size();
							callback(buf, data, false);
						}
					};

				for (int32 t = 0; t < maxNew; ++t)
				{
					const float32* logits = client->m_Lib->p_get_logits(client->m_Context);
					if (!logits) break;

					llama_token tok = sampler(logits, recent, client->m_Vocab, client->m_Lib.get());

					if (client->m_Lib->p_token_is_eog && client->m_Lib->p_token_is_eog(client->m_Vocab, tok)) break;

					// Append token text if not a control token.
					if (!(client->m_Lib->p_token_is_control && client->m_Lib->p_token_is_control(client->m_Vocab, tok)))
					{
						generated.push_back(tok);
						flushDelta();
					}

					// Update history for penalties.
					recent.push_back(tok);
					if ((int32)recent.size() > cnfg.repeat_last_n)
					{
						recent.erase(recent.begin(), recent.begin() + ((int32)recent.size() - cnfg.repeat_last_n));
					}

					// Maintain window before next step.
					trimIfNeeded();

					// Advance context with the sampled token.
					llama_batch step = client->m_Lib->p_batch_get_one(&tok, 1);
					if (client->m_Lib->p_decode(client->m_Context, step) != 0) break;

					curPos += 1;
				}

				client->m_Mutex.unlock();

				// Thread initialization parameters.
			}, prompt, callback, data, this
		);

		worker.detach();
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

	void LLamaClient::ResetChatState(std::vector<string> messages)
	{
		// Ensure that we cannot run any prompt while resetting the chat state. 
		m_Mutex.lock();
		// First clear the chat state. 
		ClearChat();
		// Do nothing if no chat messages. 
		if (messages.size() == 0)
		{
			m_Mutex.unlock();
			return;
		}

		const LLamaConfig& config = OpenComm::Config().llamaConfig;

		// Update the LLaMa cache. 
		uint32 nCtx = m_Lib->p_n_ctx(m_Context);
		llama_memory_t mem = m_Lib->p_get_memory(m_Context);
		LLamaConfig& cfg = OpenComm::Config().llamaConfig;

		// Format turns into one large message. 
		string message;
		uint64 i = 0;

		while (i < messages.size() - 1)
		{
			message += cfg.turnStartUser + messages[i++] + cfg.turnEndUser;
			message += cfg.turnStartModel + messages[i++] + cfg.turnEndModel;
		}
		// Tokenize message. 
		bool addBos = true;
		bool allowSpecial = true;
		int32 nbTokens = -m_Lib->p_tokenize(m_Vocab, message.c_str(), message.size(), nullptr, 0, addBos, allowSpecial);

		// Failed to tokenize message. 
		if (nbTokens < 0)
		{
			m_Mutex.unlock();
			return;
		}

		// Tokenize and request tokens. 
		std::vector<llama_token> tokens(nbTokens);
		m_Lib->p_tokenize(m_Vocab, message.c_str(), message.size(), tokens.data(), nbTokens, addBos, allowSpecial);

		// For now we skip any potential last turn if an uneven number of turns was passed. 
		// The function expects alternating messages user turn > model turn > user turn > etc, 
		// where the first turn is always expected to be a user turn.

		// Prefill KV: bounded chunks, explicit positions, sliding window
		int32 nBatch = config.nBatch;
		int32 seqId = 0, curPos = 0;

		int32 nKeep = (int32)nCtx;
		if (m_TokenGuard > 0 && (uint32)m_TokenGuard < nCtx)
		{
			nKeep = (int32)(nCtx - m_TokenGuard);
		}

		const llama_pos pInf =
#ifdef LLAMA_POS_MAX
			LLAMA_POS_MAX;
#else
			- 1;
#endif

		auto trimIfNeeded =
			[&]()
			{
				if (curPos < (int32)nCtx - 1) return;

				int32 drop = std::max(0, curPos + 1 - nKeep);
				if (drop <= 0) drop = std::max(1, (int32)nCtx / 8);

				// remove prefix [0, drop)
				m_Lib->p_memory_seq_rm(mem, seqId, 0, drop);

				// shift remaining tail [drop, tailMaxExclusive) by -drop
				llama_pos tailMax = m_Lib->p_memory_seq_pos_max(mem, seqId);
				if (tailMax >= 0)
				{
					m_Lib->p_memory_seq_add(mem, seqId, drop, tailMax + 1, -drop);
				}
				else
				{
					m_Lib->p_memory_seq_add(mem, seqId, drop, pInf, -drop);
				}

				curPos -= drop;
			};

		llama_batch batch = m_Lib->p_batch_init(nBatch, 0, 1);

		auto feedChunk =
			[&](const llama_token* src, int32 count) -> bool
			{
				// window/batch capacity
				int32 windowCap = ((int32)nCtx - 1) - curPos;
				if (windowCap <= 0)
				{
					trimIfNeeded();
					windowCap = ((int32)nCtx - 1) - curPos;
					if (windowCap <= 0) return false;
				}

				int32 step = std::min(count, std::min(nBatch, windowCap));

				// fill only the first [0, step) entries; no need to clear the rest
				for (int32 k = 0; k < step; ++k)
				{
					batch.token[k] = src[k];
					batch.pos[k] = curPos + k;
					batch.n_seq_id[k] = 1;
					batch.seq_id[k][0] = seqId;
					batch.logits[k] = false;
				}
				batch.n_tokens = step;

				int32 r = m_Lib->p_decode(m_Context, batch);
				if (r != 0) return false;

				curPos += step;
				return (step == count);
			};

		// stream all tokens
		{
			uint64 iTok = 0;
			while (iTok < (uint64)tokens.size())
			{
				trimIfNeeded();

				int32 remain = (int32)((uint64)tokens.size() - iTok);
				int32 windowCap = ((int32)nCtx - 1) - curPos;

				if (windowCap <= 0)
				{
					int32 extra = std::max(1, (int32)nCtx / 8);
					m_Lib->p_memory_seq_rm(mem, seqId, 0, extra);
					m_Lib->p_memory_seq_add(mem, seqId, extra, pInf, -extra);
					curPos -= extra;
					windowCap = ((int32)nCtx - 1) - curPos;
				}

				int32 step = std::min(remain, std::min(nBatch, windowCap));
				if (step <= 0)
				{
					m_Lib->p_batch_free(batch);
					m_Mutex.unlock();
					return;
				}

				if (!feedChunk(tokens.data() + iTok, step))
				{
					m_Lib->p_batch_free(batch);
					m_Mutex.unlock();
					return;
				}

				iTok += (uint64)step;
			}
		}

		m_Lib->p_batch_free(batch);

		m_Mutex.unlock();
	}



}; // End of namespace app.