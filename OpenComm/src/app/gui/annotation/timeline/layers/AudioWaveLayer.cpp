#include "AudioWaveLayer.h"
#include <ImGui/imgui_internal.h>
#include "OpenComm.h"
#include <algorithm>
#include <thread>

namespace app
{

	namespace ImGuiEx
	{
		AudioWaveLayer::AudioWaveLayer(const AudioData& data, int64 duration, float32* volume)
			: volume(volume), duration(duration)
		{
			audioWaveLOD = AudioWaveLOD{};

			std::thread bgThread([](AudioWaveLayer* layer, const AudioData& data)
				{
					// Extract the audio LODs.
					AudioWaveLOD lod = ExtractAudioWaveLOD(data);

					// Synchronize with the main thread logic when assigning data.
					OpenComm::StateMachine().AcquireBgSyncMutex();
					layer->audioWaveLOD = lod;
					OpenComm::StateMachine().ReleaseBgSyncMutex();

				}, this, data);

			bgThread.detach();
		}

		void AudioWaveLayer::DrawGuiInternal(ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset)
		{
			ImVec2 bbSize = bb.GetSize();
			TimelineGuiCtxInternal& ctxi = GetInternalCtx(ctx);
			ImGuiStyle& style = ImGui::GetStyle();
			core::Window& window = OpenComm::Window();

			drawlist->PushClipRect(bb.Min, bb.Max, true);

			ImU32 rmsColor = ImGui::GetColorU32(ImGuiCol_PlotHistogram, 1.25f);
			ImU32 peakColor = ImGui::GetColorU32(ImGuiCol_PlotHistogramHovered);

			// midline
			const float32 midY = bb.Min.y + bbSize.y * 0.5f;
			drawlist->AddLine(ImVec2(bb.Min.x, midY), ImVec2(bb.Max.x, midY), peakColor, 1.0f * window.m_ContentScaleY);

			if (audioWaveLOD.mips.empty()) { drawlist->PopClipRect(); return; }

			const int32 nbVisibleMilliseconds = GetVisibleMilliseconds(ctx);
			const float32 msPerPixel = nbVisibleMilliseconds / bbSize.x; // float32 division

			const AudioWaveMipLevel& mip = SelectMipForScale(msPerPixel); // must expose: samplesPerBucket, minPeak, maxPeak, sumSq
			if (mip.minPeakSamples.empty()) { drawlist->PopClipRect(); return; }

			// presentation offset in ms (layer + playback)
			const int64 ptsOffsetMs = int64(GetPresentatonTimeOffset(ctx)) + offset;

			// timing helpers
			const int64 sampleRate = int64(audioWaveLOD.originalSampleRate); // use the rate of the buffer used to build LOD
			const float64 samplesPerMs = float64(sampleRate) / 1000.0;
			const float64 samplesPerPixel = samplesPerMs * float64(msPerPixel);
			const float64 bucketsPerPixel = samplesPerPixel / float64(mip.samplesPerBucket);

			// total duration stop (ms)
			const int64 durationMs = duration; // existing member: media duration in milliseconds

			// drawing
			const uint64 bucketCount = mip.minPeakSamples.size();
			const float32 halfH = bbSize.y * 0.5f;
			const float32 invI16 = 1.0f / 32768.0f; // handle signed range; clamp inputs

			for (int32 px = 0; px < int32(bbSize.x); ++px)
			{
				const int64 pxStartMs = ptsOffsetMs + int64(std::floor(px * msPerPixel));
				const int64 pxEndMs = ptsOffsetMs + int64(std::floor((px + 1) * msPerPixel));

				if (pxStartMs >= durationMs) break;
				if (pxEndMs <= 0) continue;

				// convert pixel ms window -> sample indices
				const int64 sampleStart = std::max<int64>(0, int64(std::floor(float64(pxStartMs) * samplesPerMs)));
				const int64 sampleEnd = std::max<int64>(sampleStart + 1, int64(std::floor(float64(pxEndMs) * samplesPerMs)));

				// map to bucket indices [bStart, bEnd)
				const uint64 bStart = uint64(std::min<int64>(sampleStart / mip.samplesPerBucket, int64(bucketCount)));
				const uint64 bEndCeil = uint64(std::min<int64>((sampleEnd + mip.samplesPerBucket - 1) / mip.samplesPerBucket, int64(bucketCount)));
				if (bStart >= bEndCeil || bStart >= bucketCount) continue;

				// accumulate over buckets
				int16 smin = int16(INT16_MAX);
				int16 smax = int16(INT16_MIN);
				int64 ssq = 0;
				int64 usedBuckets = 0;

				for (uint64 b = bStart; b < bEndCeil; ++b)
				{
					smin = std::min(smin, mip.minPeakSamples[b]);
					smax = std::max(smax, mip.maxPeakSamples[b]);
					ssq += mip.sqrdSamples[b];
					++usedBuckets;
				}

				// safety
				if (usedBuckets == 0) continue;

				// total samples covered (approx; edge buckets may be partial)
				const float64 totalSamples = float64(usedBuckets) * float64(mip.samplesPerBucket);
				const float64 rms = std::sqrt(float64(ssq) / std::max(1.0, totalSamples));

				// normalize peaks and rms to [-1,1]
				const int16 sminClamped = (smin == std::numeric_limits<int16>::min()) ? int16(-32767) : smin;
				const int16 smaxClamped = (smax == std::numeric_limits<int16>::min()) ? int16(-32767) : smax;

				float32 vmin = float32(sminClamped) * invI16;
				float32 vmax = float32(smaxClamped) * invI16;
				float32 vrms = float32(rms) * invI16;

				// apply gain
				const float32 gain = volume[0] * ctx.masterVolume;
				vmin *= gain; vmax *= gain; vrms *= gain;

				// draw at pixel center
				const float32 x = bb.Min.x + px + 0.5f;
				const float32 cy = midY;

				// peak lines
				drawlist->AddLine(ImVec2(x, cy), ImVec2(x, cy - vmax * halfH), peakColor);
				drawlist->AddLine(ImVec2(x, cy), ImVec2(x, cy - vmin * halfH), peakColor);

				// rms band (optional)
				 drawlist->AddLine(ImVec2(x, cy - vrms * halfH), ImVec2(x, cy + vrms * halfH), rmsColor);
			}

			drawlist->PopClipRect();
		}

		std::vector<int16> AudioWaveLayer::DownmixToMono(const AudioData& data)
		{
			const uint64 frames = data.samples.size() / data.nbChannels;
			std::vector<int16> mono;
			mono.resize(frames);

			// Downsample each of the samples.
			for (uint64 f = 0; f < frames; f++)
			{
				int32 acc = 0;
				for (uint64 c = 0; c < data.nbChannels; c++)
				{
					acc += static_cast<int32>(data.samples[f * data.nbChannels + c]);
				}

				// unbiased rounding: divide by ch with rounding to nearest
				int32 avg = (acc >= 0) ?
					(acc + int32(data.nbChannels / 2)) / int32(data.nbChannels) :
					(acc - int32(data.nbChannels / 2)) / int32(data.nbChannels);

				mono[f] = int16(std::clamp(avg, int32(INT16_MIN), int32(INT16_MAX)));
			}

			return mono;
		}

		AudioWaveMipLevel AudioWaveLayer::ConstructMipL0(std::vector<int16> samples, int64 stride)
		{
			// Number of buckets (rounded up).
			const int64 buckets = (samples.size() + stride - 1) / stride;

			// Resize mip.
			AudioWaveMipLevel mip{};
			mip.samplesPerBucket = stride;
			mip.sqrdSamples.resize(buckets);
			mip.minPeakSamples.resize(buckets);
			mip.maxPeakSamples.resize(buckets);

			// Accumulate samples per bucket.
			for (int64 b = 0; b < buckets; b++)
			{
				const int64 start = b * stride;
				const int64 end = std::min<int64>(start + stride, samples.size());

				// Accumulators.
				int16 smin = INT16_MAX;
				int16 smax = INT16_MIN;
				int64 ss = 0;

				// Accumulate.
				for (int64 s = start; s < end; s++)
				{
					int16 sample = samples[s];

					smin = std::min(sample, smin);
					smax = std::max(sample, smax);
					ss += int64(sample) * int64(sample);
				}

				// Set values.
				mip.sqrdSamples[b] = ss;
				mip.minPeakSamples[b] = smin;
				mip.maxPeakSamples[b] = smax;
			}

			return mip;
		}

		AudioWaveMipLevel AudioWaveLayer::Refine(const AudioWaveMipLevel& parent)
		{
			// Half of the parent buckets.
			const uint64 parentBuckets = parent.minPeakSamples.size();
			const uint64 buckets = (parentBuckets + 1) / 1;

			// Resize mip.
			AudioWaveMipLevel mip{};
			mip.samplesPerBucket = parent.samplesPerBucket * 2;
			mip.sqrdSamples.resize(buckets);
			mip.minPeakSamples.resize(buckets);
			mip.maxPeakSamples.resize(buckets);

			// Accumulate buckets.
			for (uint64 b = 0; b < (parentBuckets >> 1); b++)
			{
				uint64 pb0 = b * 2 + 0;
				uint64 pb1 = b * 2 + 1;

				mip.sqrdSamples[b] = parent.sqrdSamples[pb0] + parent.sqrdSamples[pb1];
				mip.minPeakSamples[b] = std::min(parent.minPeakSamples[pb0], parent.minPeakSamples[pb1]);
				mip.maxPeakSamples[b] = std::max(parent.maxPeakSamples[pb0], parent.maxPeakSamples[pb1]);
			}

			// Carry over final sample if uneven number.
			if (parentBuckets & 1)
			{
				mip.sqrdSamples[buckets - 1] = parent.sqrdSamples[parentBuckets - 1];
				mip.minPeakSamples[buckets - 1] = parent.minPeakSamples[parentBuckets - 1];
				mip.maxPeakSamples[buckets - 1] = parent.maxPeakSamples[parentBuckets - 1];
			}

			return mip;
		}

		const AudioWaveMipLevel& AudioWaveLayer::SelectMipForScale(float32 msPerPixel)
		{
			// Target samples per pixel.
			const float32 target = (msPerPixel * audioWaveLOD.originalSampleRate) * 0.001f;

			// Select the mip level that is closes to the target samples per pixel.
			uint64 midx = 0;
			for (uint64 i = 0; i < audioWaveLOD.mips.size(); i++)
			{
				// Previous level was closest to target, but still under.
				if (audioWaveLOD.mips[i].samplesPerBucket > target) break;

				midx = i;
			}

			return audioWaveLOD.mips[midx];
		}

		AudioWaveLOD AudioWaveLayer::ExtractAudioWaveLOD(const AudioData& data)
		{
			AudioWaveLOD lod{};
			lod.originalSampleRate = data.sampleRate;

			// Downmix samples to mono.
			std::vector<int16> mono = DownmixToMono(data);

			// No samples to construct LOD.
			// Return empty LOD.
			if (mono.size() == 0) return lod;


			// 64 samples per bucket in level 0.
			const int64 baseStride = 64;
			// 4 seconds worth of audio per bucket.
			const int64 maxStride = std::max(baseStride, int64(data.sampleRate * 4));

			// Construct the first mip level.
			lod.mips.push_back(ConstructMipL0(mono, baseStride));

			// Refine mip level until the max stride has been reached.
			while (true)
			{
				// Retrieve previous mip.
				const AudioWaveMipLevel& prev = lod.mips.back();

				// Check if finished refining.
				if (prev.minPeakSamples.size() < 2) break;
				if (prev.samplesPerBucket >= maxStride) break;

				// Refine and add to mip.
				lod.mips.push_back(Refine(prev));
			}


			return lod;
		}


	}; // End of namespace ImGuiEx.

}; // End of namespace app.