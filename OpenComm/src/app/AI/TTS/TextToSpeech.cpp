#include "TextToSpeech.h"

#include <Python.h>
#include "app/utilities/PythonUtils.h"

extern "C" {
#include <libswresample/swresample.h>
#include <libavutil/channel_layout.h>
#include <libavutil/samplefmt.h>
#include <libavutil/avutil.h>
#include <libavutil/opt.h>
#include <libavutil/mathematics.h>
}

#include "core/debug/Log.h"
#include <algorithm>
#include "app/utilities/IteratorUtils.h" 

namespace app
{

	const std::map<string, string> TextToSpeech::s_LanguageToParam
	{
		{"english" , "en",}, {"chinese" , "zh",}, {"german" , "de",}, {"spanish" , "es",}, {"russian" , "ru",}, {"korean" , "ko",}, {"french" , "fr",}, {"japanese" , "ja",}, {"portuguese" , "pt",}, {"turkish" , "tr",}, {"polish" , "pl",}, {"catalan" , "ca",}, {"dutch" , "nl",}, {"arabic" , "ar",}, {"swedish" , "sv",}, {"italian" , "it",}, {"indonesian" , "GetID",}, {"hindi" , "hi",}, {"finnish" , "fi",}, {"vietnamese" , "vi",}, {"hebrew" , "he",}, {"ukrainian" , "uk",}, {"greek" , "el",}, {"malay" , "ms",}, {"czech" , "cs",}, {"romanian" , "ro",}, {"danish" , "da",}, {"hungarian" , "hu",}, {"tamil" , "ta",}, {"norwegian" , "no",}, {"thai" , "th",}, {"urdu" , "ur",}, {"croatian" , "hr",}, {"bulgarian" , "bg",}, {"lithuanian" , "lt",}, {"latin" , "la",}, {"maori" , "mi",}, {"malayalam" , "ml",}, {"welsh" , "cy",}, {"slovak" , "sk",}, {"telugu" , "te",}, {"persian" , "fa",}, {"latvian" , "lv",}, {"bengali" , "bn",}, {"serbian" , "sr",}, {"azerbaijani" , "az",}, {"slovenian" , "sl",}, {"kannada" , "kn",}, {"estonian" , "et",}, {"macedonian" , "mk",}, {"breton" , "br",}, {"basque" , "eu",}, {"icelandic" , "is",}, {"armenian" , "hy",}, {"nepali" , "ne",}, {"mongolian" , "mn",}, {"bosnian" , "bs",}, {"kazakh" , "kk",}, {"albanian" , "sq",}, {"swahili" , "sw",}, {"galician" , "gl",}, {"marathi" , "mr",}, {"punjabi" , "pa",}, {"sinhala" , "si",}, {"khmer" , "km",}, {"shona" , "sn",}, {"yoruba" , "yo",}, {"somali" , "so",}, {"afrikaans" , "af",}, {"occitan" , "oc",}, {"georgian" , "ka",}, {"belarusian" , "be",}, {"tajik" , "tg",}, {"sindhi" , "sd",}, {"gujarati" , "gu",}, {"amharic" , "am",}, {"yiddish" , "yi",}, {"lao" , "lo",}, {"uzbek" , "uz",}, {"faroese" , "fo",}, {"haitian creole", "ht",}, {"pashto" , "ps",}, {"turkmen" , "tk",}, {"nynorsk" , "nn",}, {"maltese" , "mt",}, {"sanskrit" , "sa",}, {"luxembourgish" , "lb",}, {"myanmar" , "my",}, {"tibetan" , "bo",}, {"tagalog" , "tl",}, {"malagasy" , "mg",}, {"assamese" , "as",}, {"tatar" , "tt",}, {"hawaiian" , "haw",}, {"lingala" , "ln",}, {"hausa" , "ha",}, {"bashkir" , "ba",}, {"javanese" , "jw",}, {"sundanese" , "su",}, { "cantonese" , "yue" }
	};

	const std::vector<string> TextToSpeech::s_Lanaguages
	{
		"english", "dutch", "afrikaans", "albanian", "amharic", "arabic", "armenian", "assamese", "azerbaijani", "bashkir", "basque", "belarusian", "bengali", "bosnian", "breton", "bulgarian", "cantonese", "catalan", "chinese", "croatian", "czech", "danish", "estonian", "faroese", "finnish", "french", "galician", "georgian", "german", "greek", "gujarati", "haitian creole", "hausa", "hebrew", "hindi", "icelandic", "indonesian", "italian", "japanese", "javanese", "kannada", "kazakh", "khmer", "korean", "lao", "latin", "latvian", "lithuanian", "lingala", "luxembourgish", "macedonian", "malagasy", "malay", "malayalam", "maltese", "maori", "marathi", "mongolian", "myanmar", "nepali", "norwegian", "nynorsk", "occitan", "pashto", "persian", "polish", "portuguese", "punjabi", "romanian", "russian", "sanskrit", "serbian", "shona", "sindhi", "sinhala", "slovak", "slovenian", "somali", "spanish", "swahili", "swedish", "tagalog", "tajik", "tamil", "tatar", "telugu", "thai", "tibetan", "turkish", "turkmen", "ukrainian", "urdu", "uzbek", "vietnamese", "welsh", "yiddish", "yoruba"
	};

	const std::vector<string> TextToSpeech::s_Models
	{
		"tiny", "base", "small", "medium", "large-v1", "large-v2", "large-v3"
	};


	std::vector<float32> TextToSpeech::ToMono16KF32Normalized(const AudioData& audio)
	{

		// Prepare resampling parameter values.
		const int32 inSampleRate = (int32)audio.sampleRate;
		const int32 inChannels = (int32)audio.nbChannels;
		const AVSampleFormat inFormat = AV_SAMPLE_FMT_S16;

		const int32 outSampleRate = 16000;
		const int32 outChannels = 1;
		const AVSampleFormat outFormat = AV_SAMPLE_FMT_FLT;


		AVChannelLayout inLayout{}, outLayout{};
		av_channel_layout_default(&inLayout, inChannels);
		av_channel_layout_default(&outLayout, outChannels);

		// Create resampler.
		SwrContext* swr = nullptr;
		if (swr_alloc_set_opts2(&swr,
			&outLayout, outFormat, outSampleRate,
			&inLayout, inFormat, inSampleRate,
			0, nullptr) < 0)
		{
			return {};
		}

		if (swr_init(swr) < 0)
		{
			swr_free(&swr);
			return {};
		}

		// Prepare input and output data.
		const int32 nbInputSamples = (int32)(audio.samples.size() / inChannels);
		const uint8* inData[1] = { reinterpret_cast<const uint8*>(audio.samples.data()) };

		int32 nbDstSamples = (int32)av_rescale_rnd(nbInputSamples, (int64)outSampleRate, inSampleRate, AV_ROUND_UP);
		std::vector<float32> out(nbDstSamples * outChannels);
		uint8* outData[1] = { reinterpret_cast<uint8*>(out.data()) };


		// convert audio samples.
		const int32 converted = swr_convert(swr, outData, nbDstSamples, inData, nbInputSamples);
		if (converted < 0)
		{
			swr_free(&swr);
			return {};
		}


		out.resize(converted * outChannels);

		swr_free(&swr);
		return out;
	}

	bool TextToSpeech::ParseTranscription(void* _ret, Transcription& out)
	{
		if (!_ret) return false;

		// Cast to PyObject.
		PyObject* ret = static_cast<PyObject*>(_ret);

		if (!ret || !PyList_Check(ret))
		{
			return false;
		}
		const Py_ssize_t n = PyList_Size(ret);
		out.clear();
		out.reserve(static_cast<uint64>(n));

		for (Py_ssize_t i = 0; i < n; ++i)
		{
			PyObject* seg = PyList_GetItem(ret, i);               // borrowed
			if (!seg || !PyTuple_Check(seg) || PyTuple_Size(seg) != 4)
			{
				return false;
			}

			auto toInt64 = [](PyObject* o)->int64_t
				{
					return static_cast<int64>(PyLong_AsLongLong(o));
				};
			auto toString = [](PyObject* o)->std::string
				{
					const char* s = PyUnicode_AsUTF8(o);
					return s ? string(s) : string();
				};

			int64 s0 = toInt64(PyTuple_GetItem(seg, 0));
			int64 e0 = toInt64(PyTuple_GetItem(seg, 1));
			string text = toString(PyTuple_GetItem(seg, 2));
			PyObject* wlist = PyTuple_GetItem(seg, 3);

			Segment S{ s0, e0, std::move(text), {} };
			if (wlist && PyList_Check(wlist))
			{
				const Py_ssize_t m = PyList_Size(wlist);

				S.words.reserve(static_cast<size_t>(m));

				for (Py_ssize_t j = 0; j < m; ++j)
				{
					PyObject* w = PyList_GetItem(wlist, j);       // borrowed

					if (!w || !PyTuple_Check(w) || PyTuple_Size(w) != 3) continue;

					int64 ws = toInt64(PyTuple_GetItem(w, 0));
					int64 we = toInt64(PyTuple_GetItem(w, 1));
					string ww = toString(PyTuple_GetItem(w, 2));
					S.words.push_back(Word{ ws, we, std::move(ww) });
				}
			}
			if (PyErr_Occurred()) return false;
			out.push_back(std::move(S));
		}

		return PyErr_Occurred() == nullptr;
	}


	Transcription TextToSpeech::Transcribe(const AudioData& audio, TranscriptionParams params)
	{
		if (!Py_IsInitialized())
		{
			core::Debug::Log("[TextToSpeech::Transcribe] Python unavailable.");
			return {};
		}

		// Convert audio to expected format for whisper.
		std::vector<float32> samples = ToMono16KF32Normalized(audio);


		PyGILState_STATE gstate = PyGILState_Ensure();


		// Load python module.

		PyObject* mod = PyImport_ImportModule("text_to_speech");


		// Failed to load python module.
		if (!mod)
		{
			string err = PythonUtils::GetPythonError();
			core::Debug::Log("[TextToSpeech::Transcribe] Failed to load module.\n%s", err.c_str());
			//PyErr_PrintEx(0);
			PyGILState_Release(gstate);
			return {};
		}


		// Load transcription function from file.
		PyObject* fn = PyObject_GetAttrString(mod, "transcribe");

		// Failed to load function.
		if (!fn || !PyCallable_Check(fn))
		{
			string err = PythonUtils::GetPythonError();
			core::Debug::Log("[TextToSpeech::Transcribe] Failed to load transcription function.\n%s", err.c_str());
			Py_XDECREF(fn);
			Py_DECREF(mod);
			PyGILState_Release(gstate);
			return {};
		}

		// Convert to python parameters.
		const std::string device = params.cuda ? "cuda" : "cpu";
		PyObject* arg0 = PyBytes_FromStringAndSize(reinterpret_cast<const char*>(samples.data()), samples.size() * sizeof(float32));
		PyObject* arg1 = PyUnicode_FromString(s_LanguageToParam.at(params.language).c_str());
		PyObject* arg2 = PyUnicode_FromString(params.model.c_str());
		PyObject* arg3 = PyLong_FromLong(params.batchSize);
		PyObject* arg4 = PyFloat_FromDouble(params.vadOnset);
		PyObject* arg5 = PyFloat_FromDouble(params.vadOffset);
		PyObject* arg6 = PyUnicode_FromString(device.c_str());
		PyObject* arg7 = PyLong_FromLong(params.nbThreads);

		// Set python arguments.
		PyObject* args = PyTuple_New(8);
		PyTuple_SET_ITEM(args, 0, arg0);
		PyTuple_SET_ITEM(args, 1, arg1);
		PyTuple_SET_ITEM(args, 2, arg2);
		PyTuple_SET_ITEM(args, 3, arg3);
		PyTuple_SET_ITEM(args, 4, arg4);
		PyTuple_SET_ITEM(args, 5, arg5);
		PyTuple_SET_ITEM(args, 6, arg6);
		PyTuple_SET_ITEM(args, 7, arg7);


		Transcription transcription{};
		PyObject* ret = PyObject_CallObject(fn, args);

		if (!ret)
		{
			core::Debug::Log("[TextToSpeech::Transcribe] An error occured in text-to-speech transcription:\n%s", PythonUtils::GetPythonError().c_str());
		}
		else
		{
			bool parsed = ParseTranscription(ret, transcription);

			if (!parsed)
			{
				core::Debug::Log("[TextToSpeech::Transcribe] An error occured in speech segments parsing:\n%s", PythonUtils::GetPythonError().c_str());
			}
		}

		Py_XDECREF(ret);
		Py_DECREF(args);
		Py_DECREF(fn);
		Py_DECREF(mod);

		PyGILState_Release(gstate);

		// Retrieve the thread from the list. 
		return transcription;
	}


}; // End of namespace app.

