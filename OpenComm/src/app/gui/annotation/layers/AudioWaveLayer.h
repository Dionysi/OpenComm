#pragma once
#include "types.h"
#include <vector>
#include "app/gui/annotation/AnnotationGuiLayer.h"
#include "app/media/AudioData.h"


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

		struct AudioWaveLayer : public AnnotationGuiLayer
		{
			/*
			* Duration of audio in ms. The total duration is determined as
			* duration - offset;
			*/
			uint64 duration;
			/*
			* Offset of audio in ms.
			*/
			uint64 offset;

			/*
			* Audio data used for rendering the samples to screen.
			* Typically an average-based reduction of the original
			* samples of the corresponding audio stream.
			*/
			AudioWaveLayerData data;

			/*
			* Initialie the ScrubberLayer with the corresponding callback functions.
			* @param[in] onScrubbing				Callback function for when the user is scrubbing the timeline.
			* @param[in] onSCrubbingEnd				Callback function for when the user stops scrubbing the timeline.
			*/
			AudioWaveLayer(AudioWaveLayerData data, uint64 duration, uint64 offset);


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
			void DrawGuiInternal(ImDrawList* drawlist, AnnotationGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID) override;
		};



	}; // End of namespace ImGuiEx.

}; // End of namespace app.