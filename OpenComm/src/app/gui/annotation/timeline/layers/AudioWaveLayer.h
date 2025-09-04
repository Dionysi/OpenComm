#pragma once
#include "types.h"
#include <vector>
#include "app/media/AudioData.h"
#include "app/gui/annotation/timeline/TimelineGuiLayer.h"


namespace app
{

	namespace ImGuiEx
	{
		struct AudioWaveLayerData
		{

			/*
			* Sampling rate used to downsample the samples.
			*/
			float32 samplerate;

			std::vector<int64> sqrdSamples;
			std::vector<int64> minPeakSamples;
			std::vector<int64> maxPeakSamples;
		};

		struct AudioWaveLayer : public TimelineGuiLayer
		{
			/*
			* Duration of audio in ms. The total duration is determined as
			* duration - offset;
			*/
			uint64 duration;

			/*
			* Audio data used for rendering the samples to screen.
			* Typically an average-based reduction of the original
			* samples of the corresponding audio stream.
			*/
			AudioWaveLayerData data;

			/*
			* Initialize the ScrubberLayer with the corresponding callback functions.
			*/
			AudioWaveLayer(AudioWaveLayerData data, uint64 duration);


			/*
			* Extract the wave layer data from the audio data of a media player.
			* The audio data is downsampled and prepared for rendering. The input
			* audio data is always treated as 16-bit signed integer samples.
			*/
			static AudioWaveLayerData ExtractWaveLayerData(const AudioData& data, uint64 sr);

		protected:
			/*
			* Draw commands for drawing the GUI for this layer.
			*/
			void DrawGuiInternal(ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, uint64 offset) override;
		};



	}; // End of namespace ImGuiEx.

}; // End of namespace app.