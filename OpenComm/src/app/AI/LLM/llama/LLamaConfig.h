#pragma once
#include "types.h"
#include "LLamaBackendSelecter.h"
#include <nlohmann/json.hpp>

namespace app
{

	struct LLamaConfig
	{

		/*
		* Path to the model that is used for inference.
		* Whenever this is left empty, the user is promped to
		* select a model from disk.
		*/
		string modelpath;
		/*
		* Compute device for solving inference.
		*/
		LLamaBackend backend = LLamaBackend::CPU;
		/*
		* Expected model indication of user turn start.
		*/
		string turnStartUser;
		/*
		* Expected model indication of user turn end.
		*/
		string turnEndUser;
		/*
		* Expected model indication of model turn start.
		*/
		string turnStartModel;
		/*
		* Expected model indication of model turn end.
		*/
		string turnEndModel;
		/*
		* RNG seed for sampling; fixes reproducibility.
		*/
		uint64 seed = 123456789u;
		/*
		* Softens/sharpens logits.
		* T < 1 sharpens: increases gaps between token probabilities, more deterministic.
		* T > 1 softens: flattens probabilities, more randomness.
		* T = 0 = greedy (always pick argmax; no sampling).
		*/
		float32 temperature = 0.7f;
		/*
		* Keep only the k highest-logit tokens before sampling; 0 disables.
		* Lower k = safer, less diverse.
		*/
		uint32 top_k = 40;
		/*
		* Nucleus sampling; keep smallest set whose cumulative prob ≤ p; 1 disables.
		*/
		float32 top_p = 0.95f;
		/*
		* Discards any token with probability < min_p (after temperature, before/after top-k depending on your pipeline).
		* Useful to remove ultra-low-probability \"glitches\". 0.0 disables.
		*/
		float32 min_p = 0.05f;
		/*
		* Penalizes tokens that appeared recently to reduce loops.
		* Larger penalty, stronger anti-repetition.
		*/
		float32 repeatPenalty = 1.1f;
		/*
		* Size of the recent-history window (in tokens) used by the repeat penalty.
		* Larger window = broader memory of what to avoid; 0 disables.
		*/
		uint32 repeatLastN = 64;
		/*
		* Upper bound on new tokens the model may generate after the prompt.
		*/
		uint32 maxResponseTokens = 256;
		/*
		* Maximum number of tokens used by the context. This includes the generated response.
		*/
		uint32 maxContextTokens = 2048;
		/*
		* Maximum number of tokens allowed to process in one decode call.
		* Must be smaller than maxContextTokens. Larger values result in 
		* more higher memory usage. Best usage is to use largest nBatch
		* that fits within memory.
		* 
		*/
		uint32 nBatch = 512;

		NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(LLamaConfig, modelpath, backend, turnStartUser, turnEndUser, turnStartModel, turnEndModel, seed, temperature, top_k, top_p, min_p, repeatPenalty, repeatLastN, maxResponseTokens, maxContextTokens)

	}; // End of struct LLamaConfig.

}; // End of namespace app.