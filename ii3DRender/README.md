# ii3DRender

Render an immutable static scene snapshot to one tightly packed linear RGBA8 image. The C++23 reference implementation supports a perspective camera, triangle geometry, flat material colors, ambient and directional lighting, one or four samples per pixel, and explicit work limits. It does not open windows, encode images, access files or own GPU resources. An application can coordinate GPU implementations through iiGPU and encode or publish pixels through existing SDK modules.

```cpp
#include <ii3DRender>
ii::render3d::Snapshot snapshot;
auto image = ii::render3d::render(snapshot, {64, 64, 1, 4096});
```

The exact camera, pixel and lighting semantics and the current feature limits are in [the contract](docs/contract.md). Animation ranges and caches belong to an external timeline renderer. The caller supplies world-space geometry and manages scene and resource lifetimes.

Build with iiSDKBuilder and iiSDKCore Contracts:

```sh
IISDKCORE_ROOT="$HOME/.local/SDK/iiSDKCore" \
  "$HOME/.local/SDK/iiSDKBuilder/bin/iisdk-builder" build \
  --mode library --project . --platform host
```

`./install.sh` installs to `~/.local/SDK/ii3DRender`; `IISDKBUILDER`, `IISDKCORE_ROOT` and `IISDK_INSTALL_PREFIX` can be overridden. CMake consumers find `ii3DRender` and link `ii3DRender::ii3DRender` or call `ii3drender_use(target)`. Configurable options include `BUILD_SHARED_LIBS`, `II3DRENDER_BUILD_EXAMPLES`, `II3DRENDER_BUILD_PYTHON` and `BUILD_TESTING`. Python's `ii3drender.render(library_path, snapshot, width=..., height=...)` calls the same native renderer and returns owned bytes. Test with `ctest --test-dir build --output-on-failure`.
