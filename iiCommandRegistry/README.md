# iiCommandRegistry

A native C++23 command catalogue for stable identities, explicit availability,
focus-sensitive targets, shortcut conflicts, metadata search, and menu/toolbar
placements. The caller owns dispatch and all UI. No menu renderer or document
text search is included. [Behavior and concurrency contract](docs/Contract.md).

```cpp
#include <iiCommandRegistry>
using namespace ii::command;

Registry registry;
Request add;
add.operation = Operation::add;
add.command = {.id="view.rulers", .title="Rulers",
               .routes={{"", "main-editor", {}}},
               .shortcuts={{.key="r", .meta=true}},
               .placements={{"menu", "View", 10}}};
Result registered = registry.execute(add);

Request choose;
choose.operation = Operation::resolve_shortcut;
choose.shortcut = {.key="r", .meta=true};
Result result = registry.execute(choose);
// Dispatch result.matches[0] only if result.status == Status::ok.
```

In Python, import `ii_command_registry`, construct the corresponding `Command`,
`Route`, `Shortcut`, and `Request` values, and call `Registry.execute`. See
[the tested example](example/example.py). Both APIs use the same native code;
Python requires the extension built for the host interpreter.

Run `./install.sh [prefix]` with an iiSDKBuilder supporting
`--project-build-directory` and iiSDKCore 0.20 installed. The default prefix is
`build/install`; `IISDK_BUILDER` selects a builder executable. CMake consumers use
`find_package(iiCommandRegistry CONFIG REQUIRED)` and either
`target_link_libraries(app PRIVATE iiCommandRegistry::iiCommandRegistry)` or
`iiCommandRegistry_use(app)`. The short public include is `<iiCommandRegistry>`.
`IICOMMANDREGISTRY_BUILD_PYTHON` and `IICOMMANDREGISTRY_BUILD_EXAMPLES` control
optional components. Add `<prefix>/share/iiCommandRegistry/python` to
`PYTHONPATH` to use the installed Python module.
