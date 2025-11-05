#pragma once
#include "types.h"

#include <map>
#include <vector>
#include <functional>
#include <thread>

#include "app/media/AudioData.h"


namespace app
{

	struct Word
	{
		int64 start;
		int64 end;
		string word;

		Word() : start(0), end(0), word("") {}

		Word(int64 start, int64 end, string word)
			: start(start), end(end), word(word)
		{

		}
	};

	struct Segment
	{
		int64 start;
		int64 end;
		string text;

		std::vector<Word> words;

		Segment() : start(0), end(0), text(""), words({}) {}

		Segment(int64 start, int64 end, string text, std::vector<Word> words)
			: start(start), end(end), text(text), words(words.begin(), words.end())
		{

		}
	};

	typedef std::vector<Segment> Transcription;

	struct TranscriptionParams
	{

		/*
		* Spoken language in audio. Any of the available
		* languages in TextToSpeech::s_Lanaguages.
		*/
		string language;
		/*
		* Model to use for inference. Any of the models from TextToSpeech::s_Models.
		* Please refer to https://huggingface.co/collections/Systran/faster-whisper-6867ecec0e757ee14896e2d3
		* for more information on the various models.
		*/
		string model = "medium";

		/*
		* Preferred batch size for inference.
		* Total number of audio chuncks decoded in parallel.
		* Use a smaller batch size to reduce memory requirements.
		*/
		int32 batchSize = 8;

		/*
		* Probability threshold that marks the start of speech.
		* Reduce this if speech is not being detected.
		*/
		float32 vadOnset = 0.500f;
		/*
		* Probability threshold that marks the end of speech.
		* Reduce this if speech is not being detected.
		*/
		float32 vadOffset = 0.363f;

		/*
		* Use cuda backend for analysis.
		*/
		bool cuda = true;
		/*
		* Number of inference threads to run whisper on.
		* Only used whenever the inference is run on the
		* CPU. Ignored if run with CUDA on the GPU.
		*/
		int32 nbThreads = 4;
	};


	class TextToSpeech
	{

	private:

		/*
		* Mapping of language strings to WhisperX parameter strings.
		*/
		const static std::map<string, string> s_LanguageToParam;

		/*
		* Convert audio data to mono 32-bit signed floating point values at 16KHz.
		*/
		static std::vector<float32> ToMono16KF32Normalized(const AudioData& audio);

		/*
		* Parse the transcription result.
		* @param[in] res				Resulting transcription from the Python call (PyObject*).
		* @param[out] out				C++ type transcription data.
		* @returns						True if successfully parsed data.
		*/
		static bool ParseTranscription(void* ret, Transcription& out);

	public:

		/*
		* Available languages for text transcription.
		*/
		const static std::vector<string> s_Lanaguages;
		/*
		* Available inference models, sorted on size.
		*/
		const static std::vector<string> s_Models;

		/*
		* Transcribers the audio through the Python embedded stt software (WhisperX).
		* The audio is first resampled to WhisperX' expected sampling format before it
		* is passed to the API.
		* Transcribing the audio data may take a while, it is generally good practice
		* to transcribe in a background thread and process the data whenever available.
		*/
		static Transcription Transcribe(const AudioData& audio, TranscriptionParams params);


	}; // End of class TextToSpeech.

}; // End of namespace app.