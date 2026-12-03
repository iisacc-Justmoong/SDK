# iiPrint

Compute 2D paper layouts and track explicit submission and cancellation results.
The application supplies the platform print-dialog and printer adapters.
The C++23 entry point is `<iiPrint>` and the CMake target is `iiPrint::iiPrint`.
See [the contract](docs/Contract.md).

The optional Python module is built with pybind11 3 and installed under
`lib/iiPrint/python`. `install.sh` uses iiSDKBuilder and accepts explicit
`IISDK_BUILDER`, `IISDK_CORE_PREFIX`, `PYBIND11_PREFIX`, and `IISDK_PREFIX` paths.
The installed package includes its Apache-2.0 license and the pybind11
BSD-3-Clause notice when Python bindings are enabled.
