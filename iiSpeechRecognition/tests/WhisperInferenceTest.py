"""Opt-in isolated real-model test; all model/audio bytes are caller supplied."""
import argparse
import array
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys
import wave

import iiSpeechRecognition as speech


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("model", type=Path)
    parser.add_argument("audio", type=Path)
    args = parser.parse_args()
    model = args.model.read_bytes()
    if hashlib.sha1(model).hexdigest() != "c78c86eb1a8faa21b369bcd33207cc90d64ae9df":
        raise ValueError("Expected the upstream ggml-tiny.en model")
    if hashlib.sha256(args.audio.read_bytes()).hexdigest() != "59dfb9a4acb36fe2a2affc14bacbee2920ff435cb13cc314a08c13f66ba7860e":
        raise ValueError("Expected the upstream JFK audio fixture")
    with wave.open(str(args.audio), "rb") as source:
        if (source.getnchannels(), source.getsampwidth(), source.getframerate()) != (1, 2, 16000):
            raise ValueError("Expected the upstream 16 kHz mono 16-bit sample")
        raw = source.readframes(source.getnframes())
    samples = array.array("h")
    samples.frombytes(raw)
    if sys.byteorder != "little":
        samples.byteswap()
    if len(samples) != 176000:
        raise ValueError("Expected the 11-second upstream JFK fixture")
    padded = [0.0] * 32000 + [sample / 32768.0 for sample in samples] + [0.0] * 32000
    audio = speech.Audio()
    audio.sample_rate, audio.channels, audio.samples = 16000, 1, padded
    request = speech.Request()
    request.job, request.backend, request.language, request.audio = "jfk-test", "whisper", "en", audio
    job = speech.start(request)

    # The application launches a separate backend process with a controlled
    # environment, supplies all data through pipes, and owns its lifecycle.
    module_root = Path(__file__).resolve().parents[1]
    worker = module_root / "example/Whisper/src/worker.py"
    sdk_python = str(Path(speech.__file__).resolve().parent)
    backend_python = str(module_root / "example/Whisper/build")
    command = [sys.executable, "-B", str(worker), sdk_python, backend_python]
    environment = {"PYTHONNOUSERSITE": "1", "PYTHONDONTWRITEBYTECODE": "1"}
    header_data = {"job": request.job, "backend": request.backend, "language": request.language,
                   "sample_rate": 16000, "channels": 1, "sample_count": len(padded),
                   "model_bytes": len(model), "threads": 4, "use_gpu": False}
    header = json.dumps(header_data).encode()
    pcm = array.array("f", padded)
    if sys.byteorder != "little":
        pcm.byteswap()
    payload = struct.pack("<I", len(header)) + header + model + pcm.tobytes()
    process = subprocess.run(command, input=payload, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                             env=environment, timeout=300, check=True)
    raw_result = json.loads(process.stdout)
    response = speech.BackendResponse()
    response.job, response.backend = raw_result["job"], raw_result["backend"]
    response.success, response.time_aligned, response.error = raw_result["success"], raw_result["time_aligned"], raw_result["error"]
    response.segments = [speech.Segment(item["start"], item["end"], item["text"]) for item in raw_result["segments"]]
    if not response.success:
        raise AssertionError("model did not process the audio: " + response.error)
    print("audio_input=accepted")
    result = speech.finish(job, response)
    segments = result.segments
    if not segments or "country" not in " ".join(segment.text for segment in segments).casefold():
        raise AssertionError("expected speech was not transcribed")
    print(json.dumps([{"start": s.start, "end": s.end, "text": s.text} for s in segments], ensure_ascii=False))
    earliest, latest = min(s.start for s in segments), max(s.end for s in segments)
    if not (1.0 <= earliest <= 3.5 and 11.5 <= latest <= 14.0):
        raise AssertionError(f"transcription did not align with padded audio: {earliest}, {latest}")
    print("time_alignment=validated")

    # Explicit C control is delivered on the worker pipe; the app separately
    # moves its own job to cancelled and discards any late backend response.
    cancel_header = json.dumps({**header_data, "wait_for_control": True}).encode()
    cancel_payload = struct.pack("<I", len(cancel_header)) + cancel_header + model + pcm.tobytes() + b"C"
    stopped = subprocess.run(command, input=cancel_payload, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                             env=environment, timeout=300, check=True)
    cancelled = json.loads(stopped.stdout)
    if cancelled["success"] or cancelled["error"] != "cancelled":
        raise AssertionError("backend cancellation was not observed")
    if speech.cancel(job).status != speech.Status.cancelled:
        raise AssertionError("SDK job did not retain cancellation")
    print("cancellation=observed")


if __name__ == "__main__":
    main()
