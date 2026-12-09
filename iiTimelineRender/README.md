# iiTimelineRender

A C++23 SDK for render work, revision-aware frame caching, cancellation, invalidation, and derived-output lifetime. The application supplies the document, its revision and change ranges, an actual renderer, and a derived-output store. The SDK neither implements the iiSharedCanvas timeline model nor reads, writes, or deletes source files. [The specification](docs/Specification.md) defines the range, reuse, cancellation, and ownership contracts.

## C++

`#include <iiTimelineRender>` exposes `Cache`, `RenderRequest`, `plan`, `complete`, `cancel`, `invalidate`, and `clear`. The plan enumerates missing frames and reusable derived tokens. An external renderer produces the missing frames; `complete` validates and atomically registers their tokens. After `cancel`, replace both the cache and plan with the returned values, forward the cancellation to the renderer, and dispose of only the returned derived tokens.

`find_package(iiTimelineRender CONFIG REQUIRED)` provides `iiTimelineRender::iiTimelineRender` and `iiTimelineRender_use(target)`. The separate [iiSharedCanvas consumer](example/SharedCanvas/src/main.cpp) shows a work-area render and rerender of only changed frames. It combines the modules at application level.

## Python

Add `lib/iiTimelineRender/python` beneath the installation prefix to `PYTHONPATH`. The native module exposes the same value types and operations. Applications own job ordering, cache persistence, output storage, and backend cancellation.

## Build

Use iiSDKBuilder in library mode with `--project-build-directory --platform host`; build outputs stay in `build/`. The project uses iiSDKCore Contracts. `IITIMELINERENDER_BUILD_PYTHON` controls the Python extension and defaults on for host builds; `IITIMELINERENDER_BUILD_EXAMPLE` enables the example; `BUILD_TESTING` and `BUILD_SHARED_LIBS` are standard CMake options. Run `ctest --test-dir build --output-on-failure`. `install.sh` installs to `~/.local/SDK/iiTimelineRender` unless `IISDK_INSTALL_PREFIX` is set.

Run `python3 -B tools/sync_docs.py` after editing Markdown, and `python3 -B tools/sync_docs.py --check` to verify all indexed JSON projections.
