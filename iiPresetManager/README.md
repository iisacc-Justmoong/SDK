# iiPresetManager

Stable identities, names, categories, versions, and explicit collision policies
for pattern and custom-shape presets. Applications own payloads and persistence.
The C++23 entry point is `<iiPresetManager>` and its CMake target is
`iiPresetManager::iiPresetManager`. See [the contract](docs/Contract.md).

The optional Python API (`IIPRESETMANAGER_BUILD_PYTHON=ON`) uses pybind11 3 and
installs under `lib/iiPresetManager/python`. Both interfaces return a proposed
catalog and leave committing it to the host. `install.sh` builds through
iiSDKBuilder; set `IISDK_BUILDER`, `IISDK_CORE_PREFIX`, `PYBIND11_PREFIX`, and
`IISDK_PREFIX` when those paths differ from the defaults.
The installed package includes its Apache-2.0 license and the pybind11
BSD-3-Clause notice when Python bindings are enabled.
