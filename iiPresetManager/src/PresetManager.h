#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace ii::preset {
// Stable kind values identify metadata namespaces; the host owns every payload.
// Appending brush preserves the existing pattern and custom-shape values.
enum class Kind { pattern, custom_shape, brush };
enum class CollisionPolicy { reject, replace };
enum class Error { none, invalid_input, invalid_catalog, id_conflict, name_conflict, stale_version, overflow };

// A record owns its metadata, not the object referenced by payload_ref.
struct Preset {
    std::string id;
    Kind kind = Kind::pattern;
    std::string name;
    std::string category;
    std::uint64_t version = 0;
    std::string payload_ref;
};

// Creation requires a new ID. Replacement explicitly names the old ID and version.
struct DefineRequest {
    std::string id;
    Kind kind = Kind::pattern;
    std::string name;
    std::string category;
    std::string payload_ref;
    CollisionPolicy policy = CollisionPolicy::reject;
    std::string replace_id;
    std::optional<std::uint64_t> expected_version;
};

// Updates identify exactly one current revision and cannot change its ID or kind.
struct UpdateRequest {
    std::string id;
    std::uint64_t expected_version = 0;
    std::string name;
    std::string category;
    std::string payload_ref;
};

// On error no proposed catalog is returned; the caller retains its original snapshot.
struct Result {
    Error error = Error::none;
    std::string message;
    std::vector<Preset> catalog;
    std::optional<Preset> preset;
    bool replaced = false;
};

// Pure proposal: requires a valid unique input snapshot; never persists or mutates it.
// Replacements retain identity and require optimistic concurrency preconditions.
[[nodiscard]] Result define(const std::vector<Preset>& catalog, const DefineRequest& request);

// Proposes a metadata/content-reference update against one exact version.
// Callers serialize concurrent commits and must revalidate the version at storage time.
[[nodiscard]] Result update(const std::vector<Preset>& catalog, const UpdateRequest& request);
} // namespace ii::preset
