#pragma once
#include <map>
#include <string>
#include <vector>

namespace ii::command {
// A named host fact and the value required for a command or route. Missing facts fail.
struct Condition { std::string fact; bool value = true; };
// A physical shortcut; the host translates platform key conventions before submitting it.
struct Shortcut { std::string key; bool control = false, alt = false, shift = false, meta = false; };
// An opaque application target for a focus scope. An empty scope is the fallback;
// an empty target on a nonempty scope uses the host-provided focused instance.
struct Route { std::string scope, target; std::vector<Condition> conditions; };
// A renderer-independent placement, ordered within an application-owned container.
struct Placement { std::string surface, container; int order = 0; };
// A command descriptor copied into the registry; IDs remain stable while registered.
struct Command {
    std::string id, title;
    std::vector<std::string> keywords;
    std::vector<Condition> conditions;
    std::vector<Route> routes;
    std::vector<Shortcut> shortcuts;
    std::vector<Placement> placements;
};
// The host supplies a fresh context for every query; focus is nearest-first.
struct Context {
    std::vector<std::string> focus;
    std::map<std::string, bool> facts;
    // For dynamic focus routes, the host supplies the current target instance per scope.
    std::map<std::string, std::string> focus_targets;
};
// One externally executable command and its host-owned target identifier.
struct Match { std::string command_id, target; };
// A placement tagged with its command; no rendering resources are owned.
struct LocatedPlacement { std::string command_id; Placement placement; };
// A potential shortcut conflict; conditions need not be active simultaneously.
struct Conflict { Shortcut shortcut; std::vector<std::string> command_ids; };
// All supported registry operations use the same entry point.
enum class Operation { add, update, remove, resolve, resolve_shortcut, search, placements, conflicts };
// A conflict or disabled result never identifies an executable command.
enum class Status { ok, invalid, duplicate, not_found, disabled, no_target, conflict };
// Inputs are copied or read for this call only and never retained by reference.
struct Request {
    Operation operation = Operation::search;
    Command command;
    std::string id, query, surface;
    Shortcut shortcut;
    Context context;
};
// A value result. For shortcut conflicts matches contains all eligible candidates,
// but none is selected; the host must not dispatch when status is conflict.
struct Result {
    Status status = Status::ok;
    std::vector<Match> matches;
    std::vector<Command> commands;
    std::vector<LocatedPlacement> placements;
    std::vector<Conflict> conflicts;
};
// Owns only value descriptors. All access must be serialized by the host.
class Registry final {
public:
    // Applies one operation; does not call another object or access external resources.
    [[nodiscard]] Result execute(const Request& request);
private:
    std::vector<Command> commands_;
};
}
