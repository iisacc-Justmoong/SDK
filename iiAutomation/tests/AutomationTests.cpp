#include <iiAutomation>
#include <iostream>
#include <limits>
using namespace ii::automation;
static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::cerr << __LINE__ << ": " #x "\n"; ++failures; } } while (false)

int main() {
    const std::vector<CommandSpec> registry = {{"replace", "1", {{"value", ValueType::text, true}}}, {"save", "2", {}}};
    const std::vector<Step> steps = {{"replace", "1", {{"value", std::string("hello")}}}, {"save", "2", {}}};
    auto prepared = prepare(registry, steps, FailurePolicy::stop);
    CHECK(prepared.error == Error::none && prepared.plan.steps.size() == 2);
    auto init = start(prepared.plan);
    CHECK(init.error == Error::none && init.state.items.size() == 2);
    if (init.error != Error::none || init.state.items.size() != 2) return 1;
    auto first = advance(init.state, {EventKind::proceed});
    CHECK(first.error == Error::none && first.action == Action::dispatch && first.dispatch->command_id == "replace");
    auto wrong = advance(first.state, {EventKind::succeeded, 1});
    CHECK(wrong.error == Error::invalid_event);
    auto ok = advance(first.state, {EventKind::succeeded, 0});
    CHECK(ok.error == Error::none && ok.state.current == 1 && ok.state.items[0].status == ItemStatus::succeeded);
    auto second = advance(ok.state, {EventKind::proceed});
    CHECK(second.error == Error::none && second.dispatch->command_id == "save");
    auto failed = advance(second.state, {EventKind::failed, 1, "disk error"});
    CHECK(failed.error == Error::none && failed.state.phase == Phase::failed && failed.state.items[1].message == "disk error");
    auto stop = advance(first.state, {EventKind::failed, 0, "bad"});
    CHECK(stop.state.phase == Phase::failed && stop.state.items[1].status == ItemStatus::skipped);
    auto continue_plan = prepare(registry, steps, FailurePolicy::proceed);
    auto run = start(continue_plan.plan);
    auto dispatched = advance(run.state, {EventKind::proceed});
    auto next = advance(dispatched.state, {EventKind::failed, 0});
    CHECK(next.state.phase == Phase::ready && next.state.items[0].status == ItemStatus::failed);
    auto next_dispatch = advance(next.state, {EventKind::proceed});
    auto finished = advance(next_dispatch.state, {EventKind::succeeded, 1});
    CHECK(finished.state.phase == Phase::completed_with_failures);
    auto cancel = advance(first.state, {EventKind::cancel});
    CHECK(cancel.state.phase == Phase::cancel_pending && cancel.action == Action::cancel_in_flight);
    auto acknowledged = advance(cancel.state, {EventKind::cancel_confirmed, 0});
    CHECK(acknowledged.state.phase == Phase::cancelled && acknowledged.state.items[0].status == ItemStatus::cancelled && acknowledged.state.items[1].status == ItemStatus::cancelled);
    auto early_cancel = advance(init.state, {EventKind::cancel});
    CHECK(early_cancel.state.phase == Phase::cancelled && early_cancel.state.items[0].status == ItemStatus::cancelled);
    auto last_pending = advance(second.state, {EventKind::cancel});
    auto last_finished = advance(last_pending.state, {EventKind::succeeded, 1});
    CHECK(last_finished.state.phase == Phase::completed && last_finished.state.items[1].status == ItemStatus::succeeded);
    CHECK(advance(last_finished.state, {EventKind::proceed}).error == Error::invalid_event);
    auto bad = steps; bad[0].arguments[0].value = true;
    CHECK(prepare(registry, bad, FailurePolicy::stop).error == Error::type_mismatch);
    bad = steps; bad[0].command_version = "0";
    CHECK(prepare(registry, bad, FailurePolicy::stop).error == Error::version_mismatch);
    bad = steps; bad[0].arguments.clear();
    CHECK(prepare(registry, bad, FailurePolicy::stop).error == Error::missing_argument);
    bad = steps; bad[0].arguments.push_back(bad[0].arguments[0]);
    CHECK(prepare(registry, bad, FailurePolicy::stop).error == Error::duplicate_argument);
    bad = steps; bad[0].command_id = "unknown";
    CHECK(prepare(registry, bad, FailurePolicy::stop).error == Error::unknown_command);
    bad = steps; bad[0].arguments[0].name = "unknown";
    CHECK(prepare(registry, bad, FailurePolicy::stop).error == Error::unknown_argument);
    auto duplicate_registry = registry; duplicate_registry.push_back(registry[0]);
    CHECK(prepare(duplicate_registry, steps, FailurePolicy::stop).error == Error::duplicate_command);
    const std::vector<CommandSpec> numeric = {{"number", "1", {{"x", ValueType::real, true}}}};
    const std::vector<Step> nonfinite = {{"number", "1", {{"x", std::numeric_limits<double>::infinity()}}}};
    CHECK(prepare(numeric, nonfinite, FailurePolicy::stop).error == Error::invalid_input);
    return failures ? 1 : 0;
}
