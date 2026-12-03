import json
from pathlib import Path
import struct
import subprocess
import sys

sys.path[:0] = [sys.argv[1], sys.argv[2]]
import iiSpeechRecognition as speech
import iiWhisperBackend as whisper

audio = speech.Audio()
audio.sample_rate, audio.channels, audio.samples = 16000, 1, [0.0] * 160
request = speech.Request()
request.job, request.backend, request.language, request.audio = "local", "whisper", "en", audio
pending = speech.start(request)
token = whisper.WhisperCancellation()
whisper.request_cancel(token)
response = whisper.recognize(pending, b"not-a-model", whisper.WhisperOptions(), token)
assert not response.success and response.error == "cancelled"

header = json.dumps({"job": "local", "backend": "whisper", "language": "en", "sample_rate": 16000,
                     "channels": 1, "sample_count": 1, "model_bytes": 1, "threads": 1, "use_gpu": False,
                     "wait_for_control": True}).encode()
payload = struct.pack("<I", len(header)) + header + b"x" + struct.pack("<f", .25) + b"C"
worker = Path(__file__).resolve().parents[1] / "src/worker.py"
result = subprocess.run([sys.executable, "-B", str(worker), sys.argv[1], sys.argv[2]], input=payload,
                        stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                        env={"PYTHONNOUSERSITE": "1", "PYTHONDONTWRITEBYTECODE": "1"}, timeout=30, check=True)
assert json.loads(result.stdout)["error"] == "cancelled"

# An application may keep the control pipe open while a silent request finishes.
# The worker must still exit cleanly, without waiting for EOF or aborting Python.
silent_header = json.dumps({"job": "silent", "backend": "whisper", "language": "en", "sample_rate": 16000,
                            "channels": 1, "sample_count": 1, "model_bytes": 1, "threads": 1,
                            "use_gpu": False}).encode()
silent_payload = struct.pack("<I", len(silent_header)) + silent_header + b"x" + struct.pack("<f", 0.0)
process = subprocess.Popen([sys.executable, "-B", str(worker), sys.argv[1], sys.argv[2]],
                           stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                           env={"PYTHONNOUSERSITE": "1", "PYTHONDONTWRITEBYTECODE": "1"})
process.stdin.write(silent_payload)
process.stdin.flush()
assert json.loads(process.stdout.readline())["success"]
assert process.wait(timeout=10) == 0, process.stderr.read().decode()
process.stdin.close()
