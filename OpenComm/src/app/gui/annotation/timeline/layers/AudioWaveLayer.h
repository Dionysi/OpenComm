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
			* Total number of samples for which an LOD was created.
			*/
			int64 samplerate;

			std::vector<int16> sqrdSamples;
			std::vector<int16> minPeakSamples;
			std::vector<int16> maxPeakSamples;
		};

		struct AudioWaveLOD
		{
			std::vector<AudioWaveMipLevel> mips;
		};

		struct AudioWaveLayer : public TimelineGuiLayer
		{

			/*
			* Duration of audio in ms. The total duration is determined as
			* duration - offset;
			*/
			int64 duration;

			/*
			* Scales the wave visualization by the volume.
			*/
			float32* volume;

			/*
			* Stores the LODs for the audio visualization.
			*/
			AudioWaveLOD audioWaveLOD;

			/*
			* Initializes the audio wave layer. Prepares audio display data from background thread.
			* @param[in] data				Audio player data.
			* @param[in] sampleRate			Rate to which the audio should be downsampled to.
			* @param[in] duration			Duration of the stream in milliseconds.
			* @param[in] volume				Pointer to the media volume for scaling the rendering.
			*/
			AudioWaveLayer(const AudioData& data, int64 sampleRate, int64 duration, float32* volume);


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
			* Constructs the mip-level from the raw audio data for the given display width.
			*/
			static AudioWaveMipLevel ConstructMipLevel(const AudioData& data, int64 rate);

			/*
			* Reduces the mip-level passed to the function to halve the sample rate.
			*/
			static AudioWaveMipLevel ReduceMipLevel(const AudioWaveMipLevel& other);
		};



	}; // End of namespace ImGuiEx.

}; // End of namespace app.