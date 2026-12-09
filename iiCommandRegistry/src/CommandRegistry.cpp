#include "CommandRegistry.h"
#include <algorithm>
#include <map>
#include <set>
#include <tuple>
#include <utility>

namespace ii::command {
namespace {
// ASCII folding is deterministic across locales and does not pretend to be Unicode normalization.
std::string folded(std::string value) {
    for (char& c : value) if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    return value;
}
// One canonical key gives registration, resolution and conflict reporting identical semantics.
auto shortcut_key(const Shortcut& shortcut) {
    return std::tuple{folded(shortcut.key), shortcut.control, shortcut.alt, shortcut.shift, shortcut.meta};
}
// A missing fact never satisfies a requirement, including one expecting false.
bool conditions_met(const std::vector<Condition>& conditions, const Context& context) {
    return std::ranges::all_of(conditions, [&](const Condition& condition) {
        const auto found = context.facts.find(condition.fact);
        return found != context.facts.end() && found->second == condition.value;
    });
}
// Validation prevents ambiguous local definitions without predicting future context.
bool valid_command(const Command& command) {
    if (command.id.empty() || command.title.empty() || command.routes.empty()) return false;
    auto valid_conditions = [](const auto& conditions) {
        std::set<std::string> names;
        for (const auto& c : conditions) if (c.fact.empty() || !names.insert(c.fact).second) return false;
        return true;
    };
    if (!valid_conditions(command.conditions)) return false;
    std::set<std::string> scopes;
    for (const auto& route : command.routes)
        if ((route.scope.empty() && route.target.empty()) || !scopes.insert(route.scope).second || !valid_conditions(route.conditions)) return false;
    std::set<decltype(shortcut_key(Shortcut{}))> keys;
    for (const auto& shortcut : command.shortcuts)
        if (shortcut.key.empty() || !keys.insert(shortcut_key(shortcut)).second) return false;
    for (const auto& placement : command.placements)
        if ((placement.surface != "menu" && placement.surface != "toolbar") || placement.container.empty()) return false;
    return true;
}
// Route lookup is local to descriptors; returned target IDs never grant authority themselves.
std::pair<Status, Match> resolve(const Command& command, const Context& context) {
    if (!conditions_met(command.conditions, context)) return {Status::disabled, {}};
    for (const auto& scope : context.focus) {
        if (scope.empty()) continue;
        for (const auto& route : command.routes)
            if (route.scope == scope && conditions_met(route.conditions, context)) {
                if (!route.target.empty()) return {Status::ok, {command.id, route.target}};
                const auto target = context.focus_targets.find(scope);
                if (target != context.focus_targets.end() && !target->second.empty())
                    return {Status::ok, {command.id, target->second}};
            }
    }
    for (const auto& route : command.routes)
        if (route.scope.empty() && conditions_met(route.conditions, context))
            return {Status::ok, {command.id, route.target}};
    return {Status::no_target, {}};
}
}

Result Registry::execute(const Request& request) {
    Result result;
    const auto found = std::ranges::find(commands_, request.id, &Command::id);
    switch (request.operation) {
    case Operation::add:
        if (!valid_command(request.command)) { result.status = Status::invalid; break; }
        if (std::ranges::any_of(commands_, [&](const auto& c) { return c.id == request.command.id; })) {
            result.status = Status::duplicate; break;
        }
        commands_.push_back(request.command);
        break;
    case Operation::update: {
        if (!valid_command(request.command)) { result.status = Status::invalid; break; }
        const auto existing = std::ranges::find(commands_, request.command.id, &Command::id);
        if (existing == commands_.end()) result.status = Status::not_found;
        else *existing = request.command;
        break;
    }
    case Operation::remove:
        if (found == commands_.end()) result.status = Status::not_found;
        else commands_.erase(found);
        break;
    case Operation::resolve:
        if (found == commands_.end()) { result.status = Status::not_found; break; }
        {
            auto [status, match] = resolve(*found, request.context);
            result.status = status;
            if (status == Status::ok) result.matches.push_back(std::move(match));
        }
        break;
    case Operation::resolve_shortcut: {
        if (request.shortcut.key.empty()) { result.status = Status::invalid; break; }
        bool known = false, target_missing = false;
        for (const auto& command : commands_) {
            if (!std::ranges::any_of(command.shortcuts, [&](const auto& key) { return shortcut_key(key) == shortcut_key(request.shortcut); })) continue;
            known = true;
            auto [status, match] = resolve(command, request.context);
            if (status == Status::ok) result.matches.push_back(std::move(match));
            else if (status == Status::no_target) target_missing = true;
        }
        if (result.matches.size() > 1) result.status = Status::conflict;
        else if (result.matches.empty()) result.status = !known ? Status::not_found : target_missing ? Status::no_target : Status::disabled;
        break;
    }
    case Operation::search: {
        const auto query = folded(request.query);
        for (const auto& command : commands_) {
            bool matches = folded(command.id).find(query) != std::string::npos || folded(command.title).find(query) != std::string::npos;
            for (const auto& word : command.keywords) matches |= folded(word).find(query) != std::string::npos;
            if (matches) result.commands.push_back(command);
        }
        break;
    }
    case Operation::placements:
        if (request.surface != "menu" && request.surface != "toolbar") { result.status = Status::invalid; break; }
        for (const auto& command : commands_) for (const auto& placement : command.placements)
            if (placement.surface == request.surface) result.placements.push_back({command.id, placement});
        std::stable_sort(result.placements.begin(), result.placements.end(), [](const auto& a, const auto& b) {
            if (a.placement.container != b.placement.container) return a.placement.container < b.placement.container;
            return a.placement.order < b.placement.order;
        });
        break;
    case Operation::conflicts: {
        using Key = decltype(shortcut_key(Shortcut{}));
        std::map<Key, Conflict> groups;
        for (const auto& command : commands_) for (const auto& shortcut : command.shortcuts) {
            auto& group = groups[shortcut_key(shortcut)];
            group.shortcut = shortcut;
            group.command_ids.push_back(command.id);
        }
        for (auto& [key, group] : groups) if (group.command_ids.size() > 1) result.conflicts.push_back(std::move(group));
        break;
    }
    default:
        result.status = Status::invalid;
        break;
    }
    return result;
}
}
