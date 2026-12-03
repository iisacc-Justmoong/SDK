# iiSpeechRecognition

A C++23 SDK for backend-neutral speech jobs and validated, time-aligned text segments. The application supplies interleaved PCM, a language, and the backend; it maps returned audio-relative times to a sequence and creates captions. A backend that accepts audio is not assumed to provide time alignment. [The specification](docs/Specification.md) defines validation, cancellation, and ownership.

## C++ and Python

`#include <iiSpeechRecognition>` exposes `Request`, `start`, `BackendResponse`, `finish`, and `cancel`. A backend response must explicitly state whether it provides time alignment; the SDK checks identity, UTF-8, interval order, finite times, and audio duration. The application forwards cancellation to the selected backend and must retain the returned current job state.

`find_package(iiSpeechRecognition CONFIG REQUIRED)` provides `iiSpeechRecognition::iiSpeechRecognition` and `iiSpeechRecognition_use(target)`. The native Python module provides the same values and operations from the installation's `lib/iiSpeechRecognition/python` directory.

## Example local backend

The separate [Whisper example](example/Whisper/CMakeLists.txt) demonstrates an application-owned backend. Configure it with the installed SDK and compatible whisper.cpp package (`whisper_DIR`, and `ggml_DIR` if needed). Its C++ and `iiWhisperBackend` Python APIs accept explicit model bytes and 16 kHz mono PCM. `WhisperCancellation` provides cooperative cancellation; `WhisperOptions` selects worker count and GPU use, subject to the supplied backend build. The SDK itself neither links whisper.cpp nor downloads models.

Upstream whisper.cpp and ggml use process-global logging and environment variables and can activate additional backends. Applications must isolate this external backend in a controlled execution environment with explicit output permissions. The example's `src/worker.py` accepts model and PCM data through application-owned pipes and emits a backend response for `finish`. Build the example with iiSDKBuilder's library mode and its own `build/`; `tests/WhisperInferenceTest.py` illustrates the isolated protocol. The example was compiled with whisper.cpp 1.9.6 and tested on macOS with the tiny.en model and an English speech sample padded with silence. This verifies one coarse segment-alignment case, not word-level timing, broad recognition accuracy, or other platforms.

## Build

Use iiSDKBuilder in library mode with `--project-build-directory --platform host`; build outputs stay in `build/`. The project uses iiSDKCore Contracts. `IISPEECHRECOGNITION_BUILD_PYTHON` controls the Python extension and defaults on for host builds; `IISPEECHRECOGNITION_BUILD_EXAMPLE` enables the example; `BUILD_TESTING` and `BUILD_SHARED_LIBS` are standard CMake options. Run `ctest --test-dir build --output-on-failure`. `install.sh` installs to `~/.local/SDK/iiSpeechRecognition` unless `IISDK_INSTALL_PREFIX` is set.

Run `python3 -B tools/sync_docs.py` after editing Markdown, and `python3 -B tools/sync_docs.py --check` to verify all indexed JSON projections.
