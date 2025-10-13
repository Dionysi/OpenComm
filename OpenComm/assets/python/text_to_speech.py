import whisperx
import numpy as np
import gc
import torch

def transcribe(samples, language, model_name, batch_size, vad_onset, vad_offset, device, nb_threads):

    samples = np.frombuffer(samples, dtype=np.float32).copy()


    # Transcribe audio using Whisper.
    whisper_model = whisperx.load_model(model_name, device=device, compute_type="float32", language=language, vad_options={"vad_onset": vad_onset, "vad_offset": vad_offset})
    transcription = whisper_model.transcribe(samples, batch_size=batch_size, language=language, print_progress=True)
    
    gc.collect(); 
    torch.cuda.empty_cache(); 
    del whisper_model

    # Align transcription.
    alignment_model, alignment_metadata = whisperx.load_align_model(language_code=language, device=device)
    transcription = whisperx.align(transcription["segments"], alignment_model, alignment_metadata, samples, device, return_char_alignments=False)

    out = []
    for s in transcription["segments"]:
        ws = []
        for w in s.get("words", []):
            if "word" in w and w["word"] is not None:
                ws.append((int(w["start"]*1000), int(w["end"]*1000), w["word"]))
        out.append((int(s["start"]*1000), int(s["end"]*1000), s.get("text",""), ws))
    return out