# iiAutomation

Validate a reproducible command sequence and return one dispatch or cancellation
request at a time. The host owns command registration, execution, and persistence.
The C++23 entry point is `<iiAutomation>` and the CMake target is
`iiAutomation::iiAutomation`. See [the contract](docs/Contract.md).

The optional Python module uses pybind11 3 and installs under
`lib/iiAutomation/python`. `install.sh` uses iiSDKBuilder and accepts explicit
`IISDK_BUILDER`, `IISDK_CORE_PREFIX`, `PYBIND11_PREFIX`, and `IISDK_PREFIX` paths.
The installed package includes its Apache-2.0 license and the pybind11
BSD-3-Clause notice when Python bindings are enabled.
