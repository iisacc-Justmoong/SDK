# iiDocumentVariables

Validate one typed dataset and propose assignments for one document snapshot.
The host owns document mutation, revision checks, and undo. Text, visibility,
and image-reference variables are supported. The C++23 entry point is
`<iiDocumentVariables>` and the target is `iiDocumentVariables::iiDocumentVariables`.
See [the contract](docs/Contract.md).

The optional Python module is built with pybind11 3 and installed under
`lib/iiDocumentVariables/python`. `install.sh` uses iiSDKBuilder and accepts
explicit `IISDK_BUILDER`, `IISDK_CORE_PREFIX`, `PYBIND11_PREFIX`, and
`IISDK_PREFIX` paths.
The installed package includes its Apache-2.0 license and the pybind11
BSD-3-Clause notice when Python bindings are enabled.
