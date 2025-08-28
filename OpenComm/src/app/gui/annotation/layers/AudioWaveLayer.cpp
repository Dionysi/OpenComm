#include "AudioWaveLayer.h"
#include <ImGui/imgui_internal.h>
#include "OpenComm.h"
#include <core/debug/Log.h>

namespace app
{

	namespace ImGuiEx
	{

		AudioWaveLayer::AudioWaveLayer(AudioWaveLayerData data, uint64 duration, uint64 offset)
			: data(data), duration(duration), offset(offset)
		{
		}

		void AudioWaveLayer::DrawGuiInternal(ImDrawList* drawlist, AnnotationGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID)
		{

			// No user-input in AudioWaveLayer, no need to register to ImGui.

			// Store size of content area.
			ImVec2 bbSize = bb.GetSize();

			// Internal context information.
			AnnotationGuiCtxInternal& ctxi = GetInternalCtx(ctx);

			ImGuiStyle& style = ImGui::GetStyle();
			core::Window& window = OpenComm::GetWindow();

			drawlist->PushClipRect(bb.Min, bb.Max, true);


			// Compute the start in ms of the gui layer. Add the offset of the audio player itself.
			int32 ptsOffset = GetPresentatonTimeOffset(ctx, ctxi.scrollBarMaxWidth) + offset;

			// Calculate how many ms are represent per pixel.
			int32 nbVisibleMilliseconds = GetVisibleMilliseconds(ctx, ctxi.scrollBarMaxWidth);
			float32 msPerPixel = (float32)nbVisibleMilliseconds / bbSize.x;

			// Calculate how many audio samples should be displayed per pixel.
			float32 nbSamplesPerPixel = (msPerPixel * 1000) / data.samplerate;

			ImU32 rmsColor = ImGui::GetColorU32(ImGuiCol_PlotHistogram);
			ImU32 peakColor = ImGui::GetColorU32(ImGuiCol_PlotHistogramHovered);

			// Draw horizontal flat line.
			ImVec2 fStart(bb.Min.x, bb.Min.y + bbSize.y * 0.5f);
			ImVec2 fEnd(bb.Max.x, fStart.y);

			drawlist->AddLine(fStart, fEnd, peakColor, 1.0f * window.m_ContentScaleY);

			// Draw the audio wave in the gui for each pixel.
			for (int32 px = 0; px < bbSize.x; px++)
			{

				// Compute the start and end index of the audio samples that should be sampled.
				int32 msStart = ptsOffset + px * msPerPixel;
				int32 msEnd = msStart + msPerPixel;

				// Whenever we exceed the duration of the audio we stop drawing the audio to the screen.
				// We simply check against the duration, not adjusted for the offset, because the offset
				// is already included in the ptsOffset.
				if (msStart >= duration) break;


				// Deze indices worden niet correct berekend.
				int32 idxStart = ImClamp(int32(float32(msStart * 1000.0f) / data.samplerate), 0, (int32)data.sqrdSamples.size() - 1);
				int32 idxEnd = ImClamp(int32(float32(msEnd * 1000.0f) / data.samplerate), 0, (int32)data.sqrdSamples.size() - 1);

				// Accumulate the samples.
				int64 smin = 0, smax = 0, ssqrd = 0;
				for (int32 i = idxStart; i <= idxEnd; i++)
				{
					ssqrd += data.sqrdSamples[i];
					smin += data.minPeakSamples[i];
					smax += data.maxPeakSamples[i];
				}

				// Scale the samples by the number of samples averaged.
				float64 scale = 1.0 / float64(idxEnd - idxStart + 1);

				float32 vmin = float32((float64)smin * scale);
				float32 vmax = float32((float64)smax * scale);
				float32 vsqrd = float32((float64)ssqrd * scale);

				// Downscale to lie in the range of [0, 1]
				vmin *= (1.0f / INT16_MAX);
				vmax *= (1.0f / INT16_MAX);
				vsqrd *= (1.0f / INT16_MAX);

				// TODO: scale by the volume level.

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

			// Draw a vertical line to indicate the current pts.
			if (ctx.pts >= ptsOffset && ctx.pts <= ptsOffset + nbVisibleMilliseconds)
			{
				// Compute the position for the line.
				float32 xpos = bb.Min.x + (ctx.pts - ptsOffset) / msPerPixel;

				drawlist->AddLine(ImVec2(xpos, bb.Min.y), ImVec2(xpos, bb.Max.y), 0xFF0000FF, 1.0 * OpenComm::GetWindow().m_ContentScaleX);
			}

			drawlist->PopClipRect();
		}

		AudioWaveLayerData AudioWaveLayer::ExtractWaveLayerData(const AudioData& data, uint64 sr)
		{
			// Calculate the total number of samples that are averaged together.
			float64 nbSampleScale = float64(data.sampleRate * data.nbChannels) / (float64)sr;
			uint64 nbSamples = data.samples.size() / (uint64)nbSampleScale;

			// Prepare the data struct.
			AudioWaveLayerData layerData;
			layerData.samplerate = sr;
			layerData.sqrdSamples.resize(nbSamples);
			layerData.minPeakSamples.resize(nbSamples);
			layerData.maxPeakSamples.resize(nbSamples);

			// Prepare samples.
			for (uint64 i = 0; i < nbSamples; i++)
			{
				// Initialize values.
				layerData.sqrdSamples[i] = 0;
				layerData.minPeakSamples[i] = INT64_MAX;
				layerData.maxPeakSamples[i] = INT64_MIN;

				// Calculate the range of samples for processing.
				int32 min = int32((float64)i * nbSampleScale);
				int32 max = ImMin(min + (int32)nbSampleScale, (int32)data.samples.size());

				for (uint64 s = min; s < max; s++)
				{
					int64 sample = (int64)data.samples[s];

					layerData.maxPeakSamples[i] = ImMax(layerData.maxPeakSamples[i], sample);
					layerData.minPeakSamples[i] = ImMin(layerData.minPeakSamples[i], sample);
					layerData.sqrdSamples[i] += sample * sample;
				}

				// Finalize the rms samples.
				layerData.sqrdSamples[i] = ImSqrt(layerData.sqrdSamples[i] / (max - min));

				//if (i % 128 == 0)
				//{
				//	core::Debug::Log("%llu: %lld, %lld, %lld", i, layerData.minPeakSamples[i], layerData.maxPeakSamples[i], layerData.sqrdSamples[i]);
				//}
			}


			return layerData;
		}


	}; // End of namespace ImGuiEx.

}; // End of namespace app.