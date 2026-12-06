# iiDocumentSession

A native C++23 state machine for open document identities, activation, recent
paths, dirty state, and host-orchestrated save/discard/cancel flows. Documents,
edit history, dialogs, storage, and file writes remain host responsibilities.
The [behavior and concurrency contract](docs/Contract.md) describes each effect,
partial close, expected revision, and failure path.

```cpp
#include <iiDocumentSession>
using namespace ii::document;

Session session;
Request open;
open.operation = Operation::open;
open.document = {.id="document-1", .path="/artwork", .dirty=true};
Result state = session.execute(open);

Request close;
close.operation = Operation::close_all;
state = session.execute(close); // decide_close: host asks the user
Request decision;
decision.operation = Operation::decide;
decision.token = state.effect.token;
decision.decision = Decision::save;
state = session.execute(decision); // save: host writes a consistent snapshot
Request reply;
reply.operation = Operation::complete;
reply.token = state.effect.token;
reply.outcome = Outcome::failure;
state = session.execute(reply); // failed: document remains open and dirty
```

The equivalent Python API is `ii_document_session`; see the
[tested example](example/example.py). Both APIs use the same native state machine.
For Revert, the host must compare the effect's expected revision and atomically
replace its data only if it still matches. A successful Save a Copy never
changes the source path or dirty state.

After a normal save or Save As, the host submits `Operation::mark_saved` with
the document ID, actual saved path and the session revision captured before
writing. It keeps the document open, records the new source and recent path,
and marks it clean only if the revision still matches. An empty or conflicting
path, a concurrent edit, or another pending operation leaves state unchanged.

Run `./install.sh [prefix]` with an iiSDKBuilder supporting
`--project-build-directory` and iiSDKCore 0.20 installed. The default prefix is
`build/install`; `IISDK_BUILDER` selects a builder executable. CMake consumers use
`find_package(iiDocumentSession CONFIG REQUIRED)` and either
`target_link_libraries(app PRIVATE iiDocumentSession::iiDocumentSession)` or
`iiDocumentSession_use(app)`. The short public include is `<iiDocumentSession>`.
`IIDOCUMENTSESSION_BUILD_PYTHON` and `IIDOCUMENTSESSION_BUILD_EXAMPLES` control
optional components. Add `<prefix>/share/iiDocumentSession/python` to
`PYTHONPATH` to use the installed Python module.
