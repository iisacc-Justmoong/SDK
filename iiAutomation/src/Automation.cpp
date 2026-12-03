#include "Automation.h"

#include <iiSDKCore/Core/Text/Utf8.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <utility>

namespace ii::automation {
namespace {
bool key(const std::string& value) {
    return !value.empty() && value.find('\0') == std::string::npos && ii::core::valid_utf8(value);
}
bool valid_type(ValueType type) {
    return type == ValueType::boolean || type == ValueType::integer || type == ValueType::real || type == ValueType::text;
}
bool valid_value(const Value& value) {
    if (const auto* number = std::get_if<double>(&value)) return std::isfinite(*number);
    if (const auto* text = std::get_if<std::string>(&value)) return ii::core::valid_utf8(*text);
    return true;
}
bool matches(ValueType type, const Value& value) {
    return (type == ValueType::boolean && std::holds_alternative<bool>(value)) ||
           (type == ValueType::integer && std::holds_alternative<std::int64_t>(value)) ||
           (type == ValueType::real && std::holds_alternative<double>(value)) ||
           (type == ValueType::text && std::holds_alternative<std::string>(value));
}
PrepareResult reject(Error error, const char* message) { return {error, message, {}}; }

// Each live state must represent a prefix of completed items followed by one
// possible running item and pending items. Terminal states contain no live items.
bool valid_state(const State& state) {
    if (state.items.size() != state.plan.steps.size() || state.current > state.items.size()) return false;
    const bool live = state.phase == Phase::ready || state.phase == Phase::running || state.phase == Phase::cancel_pending;
    if (live && state.current >= state.items.size()) return false;
    if (!live && state.phase != Phase::completed && state.phase != Phase::completed_with_failures &&
        state.phase != Phase::failed && state.phase != Phase::cancelled) return false;
    if (!live && state.current != state.items.size()) return false;
    bool failure = false, cancelled = false, skipped = false;
    for (std::size_t i = 0; i < state.items.size(); ++i) {
        const auto& item = state.items[i];
        if (!ii::core::valid_utf8(item.message)) return false;
        failure |= item.status == ItemStatus::failed;
        cancelled |= item.status == ItemStatus::cancelled;
        skipped |= item.status == ItemStatus::skipped;
        if (live) {
            if (i < state.current && item.status != ItemStatus::succeeded && item.status != ItemStatus::failed) return false;
            if (i == state.current && item.status != (state.phase == Phase::ready ? ItemStatus::pending : ItemStatus::running)) return false;
            if (i > state.current && item.status != ItemStatus::pending) return false;
        } else if (item.status != ItemStatus::succeeded && item.status != ItemStatus::failed &&
                   item.status != ItemStatus::cancelled && item.status != ItemStatus::skipped) return false;
    }
    if (live && (cancelled || skipped || (failure && state.plan.failure == FailurePolicy::stop))) return false;
    if (state.phase == Phase::completed && (failure || cancelled || skipped)) return false;
    if (state.phase == Phase::completed_with_failures && (!failure || cancelled || skipped)) return false;
    if (state.phase == Phase::failed && (!failure || cancelled)) return false;
    if (state.phase == Phase::cancelled && (!cancelled || skipped)) return false;
    return true;
}
bool has_failure(const State& state) {
    return std::any_of(state.items.begin(), state.items.end(), [](const ItemResult& item) { return item.status == ItemStatus::failed; });
}
void finish(State& state) {
    state.current = state.items.size();
    state.phase = has_failure(state) ? (state.plan.failure == FailurePolicy::stop ? Phase::failed : Phase::completed_with_failures) : Phase::completed;
}
void mark_remaining(State& state, ItemStatus status, std::size_t begin) {
    for (std::size_t i = begin; i < state.items.size(); ++i) state.items[i].status = status;
    state.current = state.items.size();
}
AdvanceResult invalid(const State& state, Error error, const char* message) { return {error, message, state, Action::none, std::nullopt, 0}; }
} // namespace

PrepareResult prepare(const std::vector<CommandSpec>& registry, const std::vector<Step>& steps, FailurePolicy failure) {
    if (steps.empty() || (failure != FailurePolicy::stop && failure != FailurePolicy::proceed))
        return reject(Error::invalid_input, "sequence and failure policy are required");
    std::map<std::string, const CommandSpec*> commands;
    for (const auto& command : registry) {
        if (!key(command.id) || !key(command.version)) return reject(Error::invalid_input, "invalid command ID or version");
        if (!commands.emplace(command.id, &command).second) return reject(Error::duplicate_command, "duplicate registered command");
        std::set<std::string> names;
        for (const auto& arg : command.arguments) {
            if (!key(arg.name) || !valid_type(arg.type)) return reject(Error::invalid_input, "invalid argument specification");
            if (!names.insert(arg.name).second) return reject(Error::duplicate_argument, "duplicate argument specification");
        }
    }
    for (const auto& step : steps) {
        if (!key(step.command_id) || !key(step.command_version)) return reject(Error::invalid_input, "invalid command reference");
        const auto found = commands.find(step.command_id);
        if (found == commands.end()) return reject(Error::unknown_command, "command is not registered");
        if (found->second->version != step.command_version) return reject(Error::version_mismatch, "command version differs from registration");
        std::map<std::string, const ArgumentSpec*> expected;
        for (const auto& spec : found->second->arguments) expected.emplace(spec.name, &spec);
        std::set<std::string> supplied;
        for (const auto& arg : step.arguments) {
            if (!key(arg.name) || !valid_value(arg.value)) return reject(Error::invalid_input, "invalid argument value");
            if (!supplied.insert(arg.name).second) return reject(Error::duplicate_argument, "duplicate step argument");
            const auto spec = expected.find(arg.name);
            if (spec == expected.end()) return reject(Error::unknown_argument, "argument is not registered");
            if (!matches(spec->second->type, arg.value)) return reject(Error::type_mismatch, "argument type differs from specification");
        }
        for (const auto& spec : found->second->arguments)
            if (spec.required && !supplied.contains(spec.name)) return reject(Error::missing_argument, "required argument is missing");
    }
    return {Error::none, {}, {registry, steps, failure}};
}

StartResult start(const Plan& plan) {
    const auto checked = prepare(plan.registry, plan.steps, plan.failure);
    if (checked.error != Error::none) return {checked.error, checked.message, {}};
    State state;
    state.plan = plan;
    state.items.resize(plan.steps.size());
    return {Error::none, {}, std::move(state)};
}

AdvanceResult advance(const State& state, const Event& event) {
    if (prepare(state.plan.registry, state.plan.steps, state.plan.failure).error != Error::none || !valid_state(state))
        return invalid(state, Error::invalid_state, "invalid execution state or plan");
    if (!ii::core::valid_utf8(event.message)) return invalid(state, Error::invalid_event, "event message is not valid UTF-8");
    State next = state;
    if (state.phase == Phase::ready) {
        if (event.kind == EventKind::cancel) {
            mark_remaining(next, ItemStatus::cancelled, next.current);
            next.phase = Phase::cancelled;
            return {Error::none, {}, std::move(next), Action::finished, std::nullopt, state.current};
        }
        if (event.kind != EventKind::proceed) return invalid(state, Error::invalid_event, "expected proceed or cancel");
        next.phase = Phase::running;
        next.items[next.current].status = ItemStatus::running;
        return {Error::none, {}, std::move(next), Action::dispatch, state.plan.steps[state.current], state.current};
    }
    if (state.phase != Phase::running && state.phase != Phase::cancel_pending)
        return invalid(state, Error::invalid_event, "sequence is already terminal");
    if (state.phase == Phase::running && event.kind == EventKind::cancel) {
        next.phase = Phase::cancel_pending;
        return {Error::none, {}, std::move(next), Action::cancel_in_flight, std::nullopt, state.current};
    }
    if ((event.kind != EventKind::succeeded && event.kind != EventKind::failed && event.kind != EventKind::cancel_confirmed) ||
        event.index != state.current || (event.kind == EventKind::cancel_confirmed && state.phase != Phase::cancel_pending))
        return invalid(state, Error::invalid_event, "result does not match the in-flight command");
    auto& item = next.items[next.current];
    item.message = event.message;
    item.status = event.kind == EventKind::succeeded ? ItemStatus::succeeded
                : event.kind == EventKind::failed ? ItemStatus::failed : ItemStatus::cancelled;
    const auto following = next.current + 1;
    if (event.kind == EventKind::cancel_confirmed) {
        mark_remaining(next, ItemStatus::cancelled, following);
        next.phase = Phase::cancelled;
    } else if (state.phase == Phase::cancel_pending && following < next.items.size()) {
        mark_remaining(next, ItemStatus::cancelled, following);
        next.phase = Phase::cancelled;
    } else if (event.kind == EventKind::failed && state.plan.failure == FailurePolicy::stop) {
        mark_remaining(next, ItemStatus::skipped, following);
        next.phase = Phase::failed;
    } else if (following == next.items.size()) {
        finish(next);
    } else {
        next.current = following;
        next.phase = Phase::ready;
        return {Error::none, {}, std::move(next), Action::none, std::nullopt, state.current};
    }
    return {Error::none, {}, std::move(next), Action::finished, std::nullopt, state.current};
}
} // namespace ii::automation
