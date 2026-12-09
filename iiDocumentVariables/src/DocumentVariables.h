#pragma once
#include <string>
#include <variant>
#include <vector>

namespace ii::variables {
enum class Type { text, visibility, image_reference };
enum class MissingPolicy { reject, keep_existing };
enum class DuplicatePolicy { reject, first, last };
enum class Error { none, invalid_input, duplicate_definition, duplicate_target, duplicate_value, unknown_variable, type_mismatch, missing_value };

// A host-owned asset identifier; this module never dereferences it.
struct ImageReference { std::string id; };
using Value = std::variant<std::string, bool, ImageReference>;

// A definition assigns an exact host-supplied UTF-8 name to one supported value type.
struct Definition { std::string name; Type type = Type::text; };
// A binding maps a variable to a host-owned document target; target IDs must be unique.
struct Binding { std::string variable; std::string target; };
// A dataset entry owns a value; duplicate handling is selected explicitly on the request.
struct Entry { std::string variable; Value value; };
// The request is a complete value snapshot. Revision interpretation belongs to the host.
struct Request {
    std::string revision;
    std::vector<Definition> definitions;
    std::vector<Binding> bindings;
    std::vector<Entry> values;
    MissingPolicy missing = MissingPolicy::reject;
    DuplicatePolicy duplicate = DuplicatePolicy::reject;
};

// A proposed assignment owns a copy of its value and refers to one host-owned target.
struct Assignment { std::string variable; std::string target; Value value; };
// On success the host gets all assignments and missing names; failure carries neither.
struct Result {
    Error error = Error::none;
    std::string message;
    std::string revision;
    std::vector<Assignment> assignments;
    std::vector<std::string> missing;
};

// Validates the complete dataset and returns a proposal; no document is accessed or changed.
// On failure there are no assignments. The caller serializes and commits a successful result.
[[nodiscard]] Result apply(const Request& request);
} // namespace ii::variables
