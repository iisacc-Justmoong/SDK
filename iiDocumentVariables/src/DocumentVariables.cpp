#include "DocumentVariables.h"

#include <iiSDKCore/Core/Text/Utf8.h>
#include <map>
#include <set>
#include <utility>

namespace ii::variables {
namespace {
// Identifiers are exact UTF-8 keys and cannot contain embedded NULs.
bool key(const std::string& value) {
    return !value.empty() && value.find('\0') == std::string::npos && ii::core::valid_utf8(value);
}
bool valid_type(Type type) { return type == Type::text || type == Type::visibility || type == Type::image_reference; }
bool matches(Type type, const Value& value) {
    return (type == Type::text && std::holds_alternative<std::string>(value)) ||
           (type == Type::visibility && std::holds_alternative<bool>(value)) ||
           (type == Type::image_reference && std::holds_alternative<ImageReference>(value));
}
bool valid_value(const Value& value) {
    if (const auto* text = std::get_if<std::string>(&value)) return ii::core::valid_utf8(*text);
    if (const auto* image = std::get_if<ImageReference>(&value)) return key(image->id);
    return true;
}
// Failure carries no partial proposal or revision that could be accidentally committed.
Result fail(Error error, const char* message) { return {error, message, {}, {}, {}}; }
} // namespace

Result apply(const Request& request) {
    if ((request.missing != MissingPolicy::reject && request.missing != MissingPolicy::keep_existing) ||
        (request.duplicate != DuplicatePolicy::reject && request.duplicate != DuplicatePolicy::first &&
         request.duplicate != DuplicatePolicy::last)) return fail(Error::invalid_input, "invalid policy");
    std::map<std::string, Type> definitions;
    for (const auto& item : request.definitions) {
        if (!key(item.name) || !valid_type(item.type)) return fail(Error::invalid_input, "invalid variable definition");
        if (!definitions.emplace(item.name, item.type).second)
            return fail(Error::duplicate_definition, "duplicate variable definition");
    }
    std::set<std::string> targets;
    for (const auto& binding : request.bindings) {
        if (!key(binding.variable) || !key(binding.target)) return fail(Error::invalid_input, "invalid binding");
        if (!definitions.contains(binding.variable)) return fail(Error::unknown_variable, "binding references an unknown variable");
        if (!targets.insert(binding.target).second) return fail(Error::duplicate_target, "target has multiple bindings");
    }
    std::map<std::string, const Entry*> selected;
    for (const auto& entry : request.values) {
        if (!key(entry.variable) || !valid_value(entry.value)) return fail(Error::invalid_input, "invalid dataset value");
        const auto definition = definitions.find(entry.variable);
        if (definition == definitions.end()) return fail(Error::unknown_variable, "dataset references an unknown variable");
        if (!matches(definition->second, entry.value)) return fail(Error::type_mismatch, "dataset value has the wrong type");
        const auto [where, inserted] = selected.emplace(entry.variable, &entry);
        if (!inserted) {
            if (request.duplicate == DuplicatePolicy::reject) return fail(Error::duplicate_value, "duplicate dataset value");
            if (request.duplicate == DuplicatePolicy::last) where->second = &entry;
        }
    }
    Result result;
    for (const auto& definition : request.definitions) {
        if (!selected.contains(definition.name)) result.missing.push_back(definition.name);
    }
    if (!result.missing.empty() && request.missing == MissingPolicy::reject)
        return fail(Error::missing_value, "dataset is missing a variable");
    result.revision = request.revision;
    result.assignments.reserve(request.bindings.size());
    for (const auto& binding : request.bindings) {
        const auto value = selected.find(binding.variable);
        if (value != selected.end()) result.assignments.push_back({binding.variable, binding.target, value->second->value});
    }
    return result;
}
} // namespace ii::variables
