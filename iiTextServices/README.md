# iiTextServices

Document-scoped Unicode search, non-mutating replacement plans, and spelling
suggestions over an explicitly supplied dictionary. The application owns its
document, revision checks, edit transaction, undo history, and dictionary.

The C++23 entry point is `<iiTextServices>` and its CMake target is
`iiTextServices::iiTextServices`. The module uses iiSDKCore Contracts and ICU.
See [the contract](docs/Contract.md) for offset, locale, and ownership rules.

With `IITEXTSERVICES_BUILD_PYTHON=ON` the package also installs `iiTextServices.py`
and its native extension under `lib/iiTextServices/python`. Add that directory to
`PYTHONPATH` to use `search`, `plan_replacements`, and `suggest`. Invalid input
raises `ValueError`; ICU failures raise `RuntimeError`.

`install.sh` uses iiSDKBuilder, runs the CTest suite, and installs to
`~/.local/SDK/iiTextServices`. Set `IISDK_BUILDER`, `IISDK_CORE_PREFIX`,
`IITEXTSERVICES_ICU_PREFIX`, or `IISDK_PREFIX` to select explicit paths.
The module's Apache-2.0 license is installed with the package. ICU is supplied
separately under its own license.
