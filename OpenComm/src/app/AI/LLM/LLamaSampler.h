#pragma once
#include "types.h"

#include <vector>
#include <random>
#include <algorithm>
#include <numeric>
#include <limits>
#include "LLamaLib.h"


namespace app
{
	struct SamplerConfig
	{
		uint64     seed = 123456789u;
		float32    temperature = 0.8f;      // 0   = greedy
		int32      top_k = 40;              // 0   = disabled
		float32    top_p = 0.95f;           // 1.0 = disabled
		float32    min_p = 0.05f;           // 0.0 = disabled
		float32    repeat_penalty = 1.10f;  // 1.0 = disabled
		int32      repeat_last_n = 64;      // 0   = disabled
	};

	struct LLamaSampler
	{

	private:

		std::mt19937 rng;
		SamplerConfig config;

		// Working buffers.
		std::vector<int32>     candID;
		std::vector<float32>   candLog;
		std::vector<float32>   probs;
		std::vector<float32>   cum;
		std::vector<int32>     idx;
		std::vector<int32>     keep;

		void CompactToKeep();
		void CompactToIndices(std::vector<int32>& kept);



	public:

		LLamaSampler(SamplerConfig cnfg);

		llama_token operator()(const float32* logits, const std::vector<llama_token>& recent, const llama_vocab* vocab, const LLamaLib* lib);



	}; // End of struct LLamaSampler.

}; // End of namespace app.