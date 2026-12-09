#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace ii::automation {
enum class ValueType { boolean, integer, real, text };
using Value = std::variant<bool, std::int64_t, double, std::string>;
enum class FailurePolicy { stop, proceed };
enum class Error { none, invalid_input, duplicate_command, duplicate_argument, unknown_command, unknown_argument, missing_argument, type_mismatch, version_mismatch, invalid_state, invalid_event };

// A named typed argument contract; required controls whether a step may omit it.
struct ArgumentSpec { std::string name; ValueType type = ValueType::text; bool required = true; };
// Registration is a host-supplied value snapshot, not an executable callback or object.
struct CommandSpec { std::string id; std::string version; std::vector<ArgumentSpec> arguments; };
// An argument owns its value and is checked against a registered argument specification.
struct Argument { std::string name; Value value; };
// Each step pins a registered command version and owns the arguments to dispatch.
struct Step { std::string command_id; std::string command_version; std::vector<Argument> arguments; };
// A reproducible value snapshot; the host preserves it while execution is in progress.
struct Plan { std::vector<CommandSpec> registry; std::vector<Step> steps; FailurePolicy failure = FailurePolicy::stop; };
// Failure contains no usable plan; a successful plan owns its registry and steps.
struct PrepareResult { Error error = Error::none; std::string message; Plan plan; };

enum class ItemStatus { pending, running, succeeded, failed, cancelled, skipped };
enum class Phase { ready, running, cancel_pending, completed, completed_with_failures, failed, cancelled };
enum class EventKind { proceed, succeeded, failed, cancel, cancel_confirmed };
enum class Action { none, dispatch, cancel_in_flight, finished };
// One result per planned step, including commands skipped or cancelled before dispatch.
struct ItemResult { ItemStatus status = ItemStatus::pending; std::string message; };
// A state owns its validated plan and item results; the caller serializes access to it.
struct State { Plan plan; std::size_t current = 0; Phase phase = Phase::ready; std::vector<ItemResult> items; };
// Result events identify their command index; cancellation itself is a separate request.
struct Event { EventKind kind = EventKind::proceed; std::size_t index = 0; std::string message; };
// A successful start owns pending item results; failure contains no executable state.
struct StartResult { Error error = Error::none; std::string message; State state; };
// One decision contains the next state and at most one host dispatch or cancellation action.
struct AdvanceResult { Error error = Error::none; std::string message; State state; Action action = Action::none; std::optional<Step> dispatch; std::size_t index = 0; };

// Validates the complete registry and all steps. It executes no commands or callbacks.
[[nodiscard]] PrepareResult prepare(const std::vector<CommandSpec>& registry,
                                    const std::vector<Step>& steps, FailurePolicy failure);
// Revalidates the plan and creates an owned execution state with one pending result per step.
[[nodiscard]] StartResult start(const Plan& plan);
// Applies one external event and returns at most one request for the host to execute or cancel.
// Command result events must carry the current index. No partially advanced state escapes on error.
[[nodiscard]] AdvanceResult advance(const State& state, const Event& event);
} // namespace ii::automation
