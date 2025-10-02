#include "AudioWaveLayer.h"
#include <ImGui/imgui_internal.h>
#include "OpenComm.h"
#include "core/debug/Log.h"
#include <thread>

namespace app
{

	namespace ImGuiEx
	{
		AudioWaveLayer::AudioWaveLayer(const AudioData& data, int64 sampleRate, int64 duration, float32* volume)
			: duration(duration), volume(volume)
		{
			// Initialize empty vector.
			this->audioWaveLOD.mips = {};

			std::thread bgThread([](AudioWaveLayer* layer, const AudioData& data)
				{
					// Extract the audio LODs.
					layer->audioWaveLOD = ExtractAudioWaveLOD(data);

				}, this, data);

			bgThread.detach();
		}

		void AudioWaveLayer::DrawGuiInternal(ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset)
		{

			// Store size of content area.
			ImVec2 bbSize = bb.GetSize();

			// Internal context information.
			TimelineGuiCtxInternal& ctxi = GetInternalCtx(ctx);

			ImGuiStyle& style = ImGui::GetStyle();
			core::Window& window = OpenComm::GetWindow();

			drawlist->PushClipRect(bb.Min, bb.Max, true);

			ImU32 rmsColor = ImGui::GetColorU32(ImGuiCol_PlotHistogram, 1.25f);
			ImU32 peakColor = ImGui::GetColorU32(ImGuiCol_PlotHistogramHovered);

			// Draw horizontal flat line.
			ImVec2 fStart(bb.Min.x, bb.Min.y + bbSize.y * 0.5f);
			ImVec2 fEnd(bb.Max.x, fStart.y);

			drawlist->AddLine(fStart, fEnd, peakColor, 1.0f * window.m_ContentScaleY);

			// Do not draw anything if there are no samples to render.
			if (audioWaveLOD.mips.size() == 0)
			{
				drawlist->PopClipRect();
				return;
			}


			// Calculate how many ms are represent per pixel.
			int32 nbVisibleMilliseconds = GetVisibleMilliseconds(ctx);
			float32 msPerPixel = (float32)nbVisibleMilliseconds / bbSize.x;

			int64 idealSampleRate = 1000.0f / msPerPixel;


			// Query the desired LOD.
			int32 mipIndex = 0;

			for (int32 i = 1; i < audioWaveLOD.mips.size(); i++)
			{
				if (audioWaveLOD.mips[i].samplerate < idealSampleRate) break;


				mipIndex = i++;
			}

			AudioWaveMipLevel& mip = audioWaveLOD.mips[mipIndex];

			// Compute the start in ms of the gui layer. Add the offset of the audio player itself.
			int32 ptsOffset = GetPresentatonTimeOffset(ctx) + offset;


			// Calculate how many audio samples should be displayed per pixel.
			float32 nbSamplesPerPixel = (msPerPixel * mip.samplerate) / 1000.0f;


			// Draw the audio wave in the gui for each pixel.
			for (int32 px = 0; px < bbSize.x; px++)
			{

				// Compute the start and end index of the audio samples that should be sampled.
				int32 msStart = ptsOffset + px * msPerPixel;
				int32 msEnd = msStart + msPerPixel;

				// Whenever we exceed the duration of the audio we stop drawing the audio to the screen.
				// We simply check against the duration, not adjusted for the offset, because the offset
				// is already included in the ptsOffset.
				if (msStart >= duration)
					break;

				if (msEnd < 0) continue;


				int32 idxStart = ImClamp(int32(float32(msStart * mip.samplerate) * 0.001f), 0, (int32)mip.sqrdSamples.size() - 1);
				int32 idxEnd = ImClamp(int32(float32(msEnd * mip.samplerate) * 0.001f), 0, (int32)mip.sqrdSamples.size() - 1);

				// Accumulate the samples.
				int16 smin = 0, smax = 0;
				int64 ssqrd = 0;
				for (int32 i = idxStart; i <= idxEnd; i++)
				{
					ssqrd += (int64)mip.sqrdSamples[i];
					smin = std::min(smin, mip.minPeakSamples[i]);
					smax = std::max(smax, mip.maxPeakSamples[i]);
				}

				// Scale the samples by the number of samples averaged.
				float32 vmin = (float32)smin;
				float32 vmax = (float32)smax;
				float32 vsqrd = float32((float64)ssqrd / float64(idxEnd - idxStart + 1));

				// Downscale to lie in the range of [0, 1]
				vmin /= INT16_MAX;
				vmax /= INT16_MAX;
				vsqrd /= INT16_MAX;

				// Scale by the volume level.
				vmin *= volume[0] * ctx.masterVolume;
				vmax *= volume[0] * ctx.masterVolume;
				vsqrd *= volume[0] * ctx.masterVolume;


				// Middle of the line. 
				ImVec2 center(bb.Min.x + px, bb.Min.y + bbSize.y * 0.5f);

				// Draw the lines for the peaks.
				ImVec2 maxLine(center.x, center.y - vmax * bbSize.y * 0.5f);
				drawlist->AddLine(center, maxLine, peakColor);

				ImVec2 minLine(center.x, center.y - vmin * bbSize.y * 0.5f);
				drawlist->AddLine(center, minLine, peakColor);

				// Draw the lines for the rms samples.
				ImVec2 rmsLineTop(center.x, center.y + (vsqrd * bbSize.y * 0.5f));
				ImVec2 rmsLineBot(center.x, center.y - (vsqrd * bbSize.y * 0.5f));
				drawlist->AddLine(center, rmsLineTop, rmsColor);
				drawlist->AddLine(center, rmsLineBot, rmsColor);
			}

			drawlist->PopClipRect();
		}


		AudioWaveLOD AudioWaveLayer::ExtractAudioWaveLOD(const AudioData& data)
		{
			// Construct the output struct.
			AudioWaveLOD audioWaveLOD{ };
			// Construct the first mip level.
			audioWaveLOD.mips.push_back(ConstructMipLevel(data, 1 << 14));	// Construct mip level that is the original data.

			do
			{
				audioWaveLOD.mips.push_back(ReduceMipLevel(audioWaveLOD.mips.back()));
			}
			// Reduce until we are at 1 sample per second.
			while (audioWaveLOD.mips.back().samplerate > 1);


			// Return the lod.
			return audioWaveLOD;
		}

		AudioWaveMipLevel AudioWaveLayer::ConstructMipLevel(const AudioData& data, int64 rate)
		{

			// Calculate the total number of samples that are averaged together.
			float64 nbSampleScale = float64(data.sampleRate * data.nbChannels) / (float64)rate;
			int64 nbSamples = data.samples.size() / (int64)nbSampleScale;

			AudioWaveMipLevel mip;
			mip.samplerate = rate;
			mip.sqrdSamples.resize(nbSamples);
			mip.minPeakSamples.resize(nbSamples);
			mip.maxPeakSamples.resize(nbSamples);

			// Downscale samples for each pixel.
			for (int32 i = 0; i < nbSamples; i++)
			{
				// Sample range.
				int32 start = int32((float64)i * nbSampleScale);
				int32 end = ImMin(start + (int32)nbSampleScale, (int32)data.samples.size());

				// Process range.
				int16 min = INT16_MAX;
				int16 max = INT16_MIN;
				int64 sqrd = 0;

				for (int32 s = start; s < end; s++)
				{
					min = std::min(min, data.samples[s]);
					max = std::max(max, data.samples[s]);
					sqrd += (int64)data.samples[s] * (int64)data.samples[s];
				}

				// Store min and max values.
				mip.minPeakSamples[i] = min;
				mip.maxPeakSamples[i] = max;

				// Scale and store sqrd samples.
				int64 range = end - start;
				if (range == 0) range = 1;

				mip.sqrdSamples[i] = int16(sqrd / range);
			}


			return mip;
		}

		AudioWaveMipLevel AudioWaveLayer::ReduceMipLevel(const AudioWaveMipLevel& other)
		{
			AudioWaveMipLevel mip;
			mip.samplerate = other.samplerate >> 1;

			// Reserve memory for samples.
			mip.sqrdSamples.resize(other.sqrdSamples.size() >> 1);
			mip.minPeakSamples.resize(other.minPeakSamples.size() >> 1);
			mip.maxPeakSamples.resize(other.maxPeakSamples.size() >> 1);

			// Go over all samples and average.
			int64 i = 0;
			while (i < mip.sqrdSamples.size() - 1)
			{
				int64 first = i * 2;
				int64 second = i * 2 + 1;

				mip.sqrdSamples[i] = int16(((int32)other.sqrdSamples[first] + (int32)other.sqrdSamples[second]) / 2);
				mip.minPeakSamples[i] = std::min(other.minPeakSamples[first], other.minPeakSamples[second]);
				mip.maxPeakSamples[i] = std::max(other.maxPeakSamples[first], other.maxPeakSamples[second]);

				i++;
			}

			return mip;
		}


	}; // End of namespace ImGuiEx.

}; // End of namespace app.