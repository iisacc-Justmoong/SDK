# iiAudioProcessing

A C++23 SDK for in-memory PCM mixdown, linear fades, linear crossfades, and peak normalization. It does not read or write files, access audio devices, decode codecs, resample, or modify project documents. [The specification](docs/Specification.md) defines the exact sample, fade, error, and ownership contracts.

## C++

```cpp
#include <iiAudioProcessing>

iiAudioProcessing::MixRequest request{3, 1, {{{1.0, 1.0, 1.0}, 0, 0.5, 3, 0}}};
auto mixed = iiAudioProcessing::mix(request);
auto normalized = iiAudioProcessing::normalize_peak(mixed.samples, 0.8);
```

`find_package(iiAudioProcessing CONFIG REQUIRED)` provides `iiAudioProcessing::iiAudioProcessing` and the `iiAudioProcessing_use(target)` helper. All clips use the request's channel count. The application supplies compatible sample rates and handles any conversion before mixing.

## Python

Add the installed `lib/iiAudioProcessing/python` directory to `PYTHONPATH`. The native module exposes `Clip`, `MixRequest`, `mix`, and `normalize_peak`, with the same validation and owned-result semantics as C++.

## Build

Use iiSDKBuilder in library mode with `--project-build-directory --platform host`; build outputs stay in `build/`. The project uses iiSDKCore Contracts. `IIAUDIOPROCESSING_BUILD_PYTHON` controls the Python extension and defaults on for host builds; `IIAUDIOPROCESSING_BUILD_EXAMPLE` enables the example; `BUILD_TESTING` and `BUILD_SHARED_LIBS` are standard CMake options. Run `ctest --test-dir build --output-on-failure` after the build. `install.sh` invokes iiSDKBuilder and installs to `~/.local/SDK/iiAudioProcessing` unless `IISDK_INSTALL_PREFIX` is set.

Run `python3 -B tools/sync_docs.py` after editing Markdown, and `python3 -B tools/sync_docs.py --check` to verify all indexed JSON projections.
