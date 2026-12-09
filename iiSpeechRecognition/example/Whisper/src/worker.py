"""One backend request per isolated process using caller-provided pipe data.

The caller supplies SDK/module directories, a controlled environment, and
stdin/stdout/stderr pipes. A trailing C byte requests cooperative cancellation.
"""
import array
import json
import os
import struct
import sys
import threading

sys.path[:0] = [sys.argv[1], sys.argv[2]]
import iiSpeechRecognition as speech
import iiWhisperBackend as whisper


def read_exact(size):
    chunks = []
    while size:
        chunk = os.read(sys.stdin.fileno(), min(size, 1024 * 1024))
        if not chunk:
            raise EOFError("incomplete worker input")
        chunks.append(chunk)
        size -= len(chunk)
    return b"".join(chunks)


def main():
    header_size = struct.unpack("<I", read_exact(4))[0]
    header = json.loads(read_exact(header_size))
    model = read_exact(header["model_bytes"])
    pcm = array.array("f")
    pcm.frombytes(read_exact(header["sample_count"] * 4))
    if sys.byteorder != "little":
        pcm.byteswap()
    audio = speech.Audio()
    audio.sample_rate, audio.channels, audio.samples = header["sample_rate"], header["channels"], pcm.tolist()
    request = speech.Request()
    request.job, request.backend, request.language, request.audio = header["job"], header["backend"], header["language"], audio
    job = speech.start(request)
    options = whisper.WhisperOptions()
    options.threads, options.use_gpu = header["threads"], header["use_gpu"]
    token = whisper.WhisperCancellation()

    # stdin is an explicitly supplied application pipe. Its optional control
    # byte grants no access to any other job or process state.
    def observe_cancel():
        # Raw descriptor reads do not hold Python's buffered-stdin lock while
        # the daemon waits; the process can exit even if the app keeps it open.
        if os.read(sys.stdin.fileno(), 1) == b"C":
            whisper.request_cancel(token)

    if header.get("wait_for_control", False):
        observe_cancel()
    else:
        threading.Thread(target=observe_cancel, daemon=True).start()
    result = whisper.recognize(job, model, options, token)
    output = {"job": result.job, "backend": result.backend, "success": result.success,
              "time_aligned": result.time_aligned, "error": result.error,
              "segments": [{"start": s.start, "end": s.end, "text": s.text} for s in result.segments]}
    sys.stdout.write(json.dumps(output, ensure_ascii=False) + "\n")
    sys.stdout.flush()


if __name__ == "__main__":
    main()
