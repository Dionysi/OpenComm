#pragma once
#include "types.h"
#include <vector>
#include "app/media/AudioData.h"
#include "app/gui/annotation/timeline/TimelineGuiLayer.h"


namespace app
{

	namespace ImGuiEx
	{

		struct AudioWaveMipLevel
		{

			/*
			* Number of samples that accumulated per bucket from the original data.
			*/
			int64 samplesPerBucket;

			std::vector<int64> sqrdSamples;
			std::vector<int16> minPeakSamples;
			std::vector<int16> maxPeakSamples;
		};

		struct AudioWaveLOD
		{
			/*
			* Original audio sample rate.
			*/
			int64 originalSampleRate;
			/*
			* Audio mip levels.
			*/
			std::vector<AudioWaveMipLevel> mips;
		};

		struct AudioWaveLayer : public TimelineGuiLayer
		{

			/*
			* Scales the wave visualization by the GetVolume.
			*/
			float32* volume;
			/*
			* Media duration in ms.
			*/
			int64 duration;

			/*
			* Stores the LODs for the audio visualization.
			*/
			AudioWaveLOD audioWaveLOD;

			/*
			* Initializes the audio wave layer. Prepares audio display data from background thread.
			* @param[in] data				Audio player data.
			* @param[in] duration			Media duration in ms.
			* @param[in] GetVolume				Pointer to the media GetVolume for scaling the rendering.
			*/
			AudioWaveLayer(const AudioData& data, int64 duration, float32* volume);


			/*
			* Construct an audio wave mip-map for displaying audio data at different mip-levels.
			* @param[in] data				Raw audio samples.
			* @returns						Audio display LODs.
			*/
			static AudioWaveLOD ExtractAudioWaveLOD(const AudioData& data);

		protected:
			
			/*
			* Draw commands for drawing the GUI for this layer.
			*/
			void DrawGuiInternal(ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset) override;

			/*
			* Downmix audio samples to mono.
			*/
			static std::vector<int16> DownmixToMono(const AudioData& data);
			/*
			* Construct the base mip level from the samples and the stride.
			* @param[in] samples			Audio samples, sampled to mono.
			* @param[in] stride				Number of samples per bucket.
			*/
			static AudioWaveMipLevel ConstructMipL0(std::vector<int16> samples, int64 stride);
			/*
			* Refine the parent mip by halving the number of buckets.
			*/
			static AudioWaveMipLevel Refine(const AudioWaveMipLevel& parent);

			/*
			* Select the right mip level for the current zoom level.
			* @param[in] msPerPixel				Number of milliseconds represented by a pixel.
			* @returns							The corresponding mip level for the current zoom level.
			*/
			const AudioWaveMipLevel& SelectMipForScale(float32 msPerPixel);
		};



	}; // End of namespace ImGuiEx.

}; // End of namespace app.