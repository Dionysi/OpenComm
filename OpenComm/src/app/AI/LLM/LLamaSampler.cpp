#include "LLamaSampler.h"

namespace app
{
	void LLamaSampler::CompactToKeep()
	{
		// keep holds original indices to retain
		std::vector<int32> new_id; new_id.reserve(keep.size());
		std::vector<float32> new_log; new_log.reserve(keep.size());
		for (int32 j : keep) 
		{ 
			new_id.push_back(j); 
			new_log.push_back(candLog[j]); 
		}
		candID.swap(new_id); candLog.swap(new_log);
	}

	void LLamaSampler::CompactToIndices(std::vector<int32>& kept)
	{
		
		std::vector<int32> newID; 
		newID.reserve(kept.size());
		
		std::vector<float32> newLog; 
		newLog.reserve(kept.size());
		
		std::vector<float32> newPR;  
		newPR.reserve(kept.size());
		
		for (int32 j : kept) 
		{ 
			newID.push_back(candID[j]); 
			newLog.push_back(candLog[j]); 
			newPR.push_back(probs[j]); 
		}

		candID.swap(newID); 
		candLog.swap(newLog); 
		probs.swap(newPR);
	}

	LLamaSampler::LLamaSampler(SamplerConfig cnfg)
		:config(cnfg), rng(cnfg.seed)
	{

	}

    llama_token LLamaSampler::operator()(const float32* logits, const std::vector<llama_token>& recent, const llama_vocab* vocab, const LLamaLib* lib)
    {
        const int32 n_vocab = lib->p_vocab_n_tokens(vocab);

        // workspace
        candID.resize(n_vocab);
        candLog.resize(n_vocab);
        std::iota(candID.begin(), candID.end(), 0);
        for (int32 i = 0; i < n_vocab; ++i) candLog[i] = logits[i];

        // repeat penalty
        if (config.repeat_penalty != 1.0f && config.repeat_last_n > 0) 
        {
            const int32 n = (int32)std::min<size_t>(recent.size(), (size_t)config.repeat_last_n);
            for (int32 i = 0; i < n; ++i) 
            {
                llama_token t = recent[recent.size() - 1 - i];
                float32& L = candLog[t];
                L = (L < 0.f) ? (L * config.repeat_penalty) : (L / config.repeat_penalty);
            }
        }

        // temperature
        if (config.temperature > 0.f && config.temperature != 1.f) 
        {
            const float32 invT = 1.f / config.temperature;
            for (float32& L : candLog) L *= invT;
        }

        // top-k
        if (config.top_k > 0 && config.top_k < n_vocab)
        {
            std::vector<int32> order(n_vocab);
            std::iota(order.begin(), order.end(), 0);
            std::nth_element(order.begin(), order.begin() + config.top_k, order.end(),
                [&](int32 a, int32 b) { return candLog[a] > candLog[b]; });
            keep.assign(order.begin(), order.begin() + config.top_k);
            CompactToKeep();
        }
        else 
        {
            // keep all
            keep.resize(n_vocab);
            std::iota(keep.begin(), keep.end(), 0);
        }

        // softmax over current set
        probs.resize(candID.size());
        {
            float32 mx = -std::numeric_limits<float32>::infinity();
            for (float32 L : candLog) mx = std::max(mx, L);
            float64 sum = 0.0;
            for (size_t i = 0; i < candLog.size(); ++i) {
                float64 e = std::exp((float64)(candLog[i] - mx));
                probs[i] = (float32)e;
                sum += e;
            }
            const float32 inv = (float32)(1.0 / sum);
            for (float32& p : probs) p *= inv;
        }

        // top-p / min-p
        if ((config.top_p > 0.f && config.top_p < 1.f) || (config.min_p > 0.f)) 
        {
            idx.resize(probs.size());
            std::iota(idx.begin(), idx.end(), 0);
            std::sort(idx.begin(), idx.end(), [&](int32 a, int32 b) { return probs[a] > probs[b]; });

            std::vector<int32> keep2;
            keep2.reserve(idx.size());
            float64 cum = 0.0;
            for (int32 j : idx) 
            {
                const float64 p = probs[j];
                const bool pass_top_p = (config.top_p >= 1.f) ? true : (cum + p <= config.top_p || keep2.empty());
                const bool pass_min_p = (config.min_p <= 0.f) ? true : (p >= config.min_p);
                if (pass_top_p && pass_min_p) { keep2.push_back(j); cum += p; }
            }
            if (!keep2.empty()) CompactToIndices(keep2);
        }

        // sample (greedy if temperature == 0)
        if (config.temperature == 0.f) 
        {
            int32 best = 0; float32 bestL = -std::numeric_limits<float32>::infinity();
            for (int32 i = 0; i < (int32)candID.size(); ++i)
                if (candLog[i] > bestL) { bestL = candLog[i]; best = i; }
            return (llama_token)candID[best];
        }
        else 
        {
            // build cumulative
            cum.resize(probs.size());
            float32 acc = 0.f;
            for (size_t i = 0; i < probs.size(); ++i) { acc += probs[i]; cum[i] = acc; }
            // numeric safety
            if (cum.empty()) return (llama_token)0;
            cum.back() = 1.f;
            std::uniform_real_distribution<float32> U(0.f, 1.f);
            const float32 r = U(rng);
            const auto it = std::lower_bound(cum.begin(), cum.end(), r);
            const int32 idx = (int)std::distance(cum.begin(), it);
            return (llama_token)candID[idx];
        }
	}

}; // End of namespace app.