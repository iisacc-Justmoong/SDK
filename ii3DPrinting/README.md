# ii3DPrinting

Prepare one triangle mesh for a specified printer volume. The C++23 API takes an explicit length unit, device dimensions and placement, checks finite geometry, closed manifold edges and vertex fans, orientation and fit, and returns an owned millimetre mesh or a reason for rejection. It does not slice, drive printers, write files or prove every physical printability property; see [the contract and limits](docs/contract.md).

The `validate_delivery` contract checks an externally encoded bundle, explicit destination, coordinate unit and up axis, safe relative paths and size limits without sending it. The caller may pass the validated mesh to an existing encoder such as iiVisualCodec::Asset3D and publish the entire result through its own delivery adapter. `example/visual_codec.cpp` and its optional automated integration test demonstrate binary STL encoding and the codec's metre/+Y-up output. STL does not encode those units: the receiving adapter must receive and honor the explicit unit and axis contract.

```sh
IISDKCORE_ROOT="$HOME/.local/SDK/iiSDKCore" \
  "$HOME/.local/SDK/iiSDKBuilder/bin/iisdk-builder" build \
  --mode library --project . --platform host
```

`./install.sh` installs to `~/.local/SDK/ii3DPrinting`; `IISDKBUILDER`, `IISDKCORE_ROOT` and `IISDK_INSTALL_PREFIX` can be overridden. CMake consumers find `ii3DPrinting` and link `ii3DPrinting::ii3DPrinting` or call `ii3dprinting_use(target)`. Include `<ii3DPrinting>`. Configurable options include `BUILD_SHARED_LIBS`, `II3DPRINTING_BUILD_EXAMPLES`, `II3DPRINTING_BUILD_PYTHON`, `II3DPRINTING_BUILD_CODEC_EXAMPLE` and `BUILD_TESTING`. The optional codec example links the codec only into the consuming example, never into the module.

Python's `ii3dprinting.prepare(library_path, vertices, triangles, unit="mm", device_mm=(...))` returns owned mesh data and bounds or raises `PreparationError` with a category and reason. `ii3dprinting.validate_delivery` checks the corresponding external bundle. Test with `ctest --test-dir build --output-on-failure`.
