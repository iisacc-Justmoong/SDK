#include "PresetManager.h"

#include <iiSDKCore/Core/Text/Utf8.h>
#include <algorithm>
#include <limits>
#include <set>
#include <utility>

namespace ii::preset {
namespace {
// Metadata strings are owned by the proposal; NUL is disallowed at interchange boundaries.
bool valid_string(const std::string& value) {
    return !value.empty() && value.find('\0') == std::string::npos && ii::core::valid_utf8(value);
}
// Only declared kinds participate in conflict and catalog validation.
bool valid_kind(Kind value) {
    return value == Kind::pattern || value == Kind::custom_shape || value == Kind::brush;
}
bool valid_catalog(const std::vector<Preset>& catalog) {
    std::set<std::string> ids;
    std::set<std::pair<Kind, std::string>> names;
    for (const auto& item : catalog) {
        if (!valid_string(item.id) || !valid_string(item.name) || !valid_string(item.category) ||
            !valid_string(item.payload_ref) || !valid_kind(item.kind) || item.version == 0 ||
            !ids.insert(item.id).second || !names.emplace(item.kind, item.name).second) return false;
    }
    return true;
}
// Failure never contains a partly changed catalog or an affected record.
Result fail(Error error, const char* message) { return {error, message, {}, std::nullopt, false}; }
} // namespace

Result define(const std::vector<Preset>& catalog, const DefineRequest& request) {
    if (!valid_catalog(catalog)) return fail(Error::invalid_catalog, "invalid catalog snapshot");
    if (!valid_kind(request.kind) || !valid_string(request.name) || !valid_string(request.category) ||
        !valid_string(request.payload_ref) ||
        (request.policy != CollisionPolicy::reject && request.policy != CollisionPolicy::replace))
        return fail(Error::invalid_input, "invalid definition metadata or policy");
    const auto collision = std::find_if(catalog.begin(), catalog.end(), [&](const Preset& item) {
        return item.kind == request.kind && item.name == request.name;
    });
    if (collision != catalog.end()) {
        if (request.policy == CollisionPolicy::reject) return fail(Error::name_conflict, "preset name already exists");
        if (request.replace_id != collision->id || (!request.id.empty() && request.id != collision->id))
            return fail(Error::id_conflict, "replacement must identify the existing preset");
        if (!request.expected_version || *request.expected_version != collision->version)
            return fail(Error::stale_version, "replacement version is missing or stale");
        if (collision->version == std::numeric_limits<std::uint64_t>::max())
            return fail(Error::overflow, "preset version cannot advance");
        Result result;
        result.catalog = catalog;
        auto& changed = result.catalog[static_cast<std::size_t>(collision - catalog.begin())];
        changed.category = request.category;
        changed.payload_ref = request.payload_ref;
        ++changed.version;
        result.preset = changed;
        result.replaced = true;
        return result;
    }
    if (!valid_string(request.id) || !request.replace_id.empty() || request.expected_version)
        return fail(Error::invalid_input, "new definitions require a new ID and no replacement preconditions");
    if (std::any_of(catalog.begin(), catalog.end(), [&](const Preset& item) { return item.id == request.id; }))
        return fail(Error::id_conflict, "preset ID already exists");
    Result result;
    result.catalog = catalog;
    result.preset = Preset{request.id, request.kind, request.name, request.category, 1, request.payload_ref};
    result.catalog.push_back(*result.preset);
    return result;
}

Result update(const std::vector<Preset>& catalog, const UpdateRequest& request) {
    if (!valid_catalog(catalog)) return fail(Error::invalid_catalog, "invalid catalog snapshot");
    if (!valid_string(request.id) || !valid_string(request.name) || !valid_string(request.category) ||
        !valid_string(request.payload_ref) || request.expected_version == 0)
        return fail(Error::invalid_input, "invalid update metadata");
    const auto found = std::find_if(catalog.begin(), catalog.end(), [&](const Preset& item) { return item.id == request.id; });
    if (found == catalog.end()) return fail(Error::invalid_input, "unknown preset ID");
    if (found->version != request.expected_version) return fail(Error::stale_version, "update version is stale");
    if (found->version == std::numeric_limits<std::uint64_t>::max()) return fail(Error::overflow, "preset version cannot advance");
    if (std::any_of(catalog.begin(), catalog.end(), [&](const Preset& item) {
            return item.id != request.id && item.kind == found->kind && item.name == request.name;
        })) return fail(Error::name_conflict, "preset name already exists");
    Result result;
    result.catalog = catalog;
    auto& changed = result.catalog[static_cast<std::size_t>(found - catalog.begin())];
    changed.name = request.name;
    changed.category = request.category;
    changed.payload_ref = request.payload_ref;
    ++changed.version;
    result.preset = changed;
    return result;
}
} // namespace ii::preset
