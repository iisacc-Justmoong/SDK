#include <iiCommandRegistry>
// A host may route the returned target to an editor without granting the registry
// a pointer, callback, or ownership of that editor.
ii::command::Result example_rulers_resolution() {
    using namespace ii::command;
    Registry registry;
    Request add;
    add.operation = Operation::add;
    add.command = {.id="view.rulers", .title="Rulers", .routes={{"", "main-editor", {}}},
                   .shortcuts={{.key="r", .meta=true}}, .placements={{"menu", "View", 10}}};
    auto registered = registry.execute(add);
    if (registered.status != Status::ok) return registered;
    Request resolve;
    resolve.operation = Operation::resolve_shortcut;
    resolve.shortcut = {.key="r", .meta=true};
    return registry.execute(resolve);
}
