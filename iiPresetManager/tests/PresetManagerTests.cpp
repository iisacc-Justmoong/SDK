#include <iiPresetManager>
#include <iostream>
#include <limits>
using namespace ii::preset;
static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::cerr << __LINE__ << ": " #x "\n"; ++failures; } } while (false)

int main() {
    const std::vector<Preset> empty;
    DefineRequest request{"pattern-1", Kind::pattern, "Grid", "Geometry", "asset:v1"};
    auto made = define(empty, request);
    CHECK(made.error == Error::none && made.catalog.size() == 1 && made.preset->version == 1);
    if (made.catalog.empty() || !made.preset) return 1;
    CHECK(empty.empty() && made.preset->id == "pattern-1");
    auto duplicate = define(made.catalog, request);
    CHECK(duplicate.error == Error::name_conflict && duplicate.catalog.empty());
    request.policy = CollisionPolicy::replace;
    request.replace_id = "pattern-1";
    request.expected_version = 1;
    request.payload_ref = "asset:v2";
    auto replaced = define(made.catalog, request);
    CHECK(replaced.error == Error::none && replaced.replaced && replaced.preset->id == "pattern-1");
    if (!replaced.preset) return 1;
    CHECK(replaced.preset->version == 2 && replaced.preset->payload_ref == "asset:v2");
    CHECK(made.catalog[0].version == 1);
    CHECK(define(replaced.catalog, request).error == Error::stale_version);
    request.replace_id = "wrong";
    CHECK(define(made.catalog, request).error == Error::id_conflict);
    request = {"shape-1", Kind::custom_shape, "Grid", "Shapes", "shape:v1"};
    auto shape = define(replaced.catalog, request);
    CHECK(shape.error == Error::none && shape.catalog.size() == 2);
    // Existing values remain stable for stored and foreign-language metadata.
    static_assert(static_cast<int>(Kind::pattern) == 0 && static_cast<int>(Kind::custom_shape) == 1);
    static_assert(static_cast<int>(Kind::brush) == 2);
    // Brush metadata is independent of image storage, but shares the same version contract.
    request = {"brush-1", static_cast<Kind>(2), "Grid", "Brushes", "brush:v1"};
    auto brush = define(shape.catalog, request);
    CHECK(brush.error == Error::none && brush.preset && brush.preset->version == 1);
    if (!brush.preset) return 1;
    CHECK(define(brush.catalog, request).error == Error::name_conflict);
    request.policy = CollisionPolicy::replace;
    request.replace_id = "brush-1";
    request.expected_version = 1;
    request.payload_ref = "brush:v2";
    auto changed_brush = define(brush.catalog, request);
    CHECK(changed_brush.error == Error::none && changed_brush.preset && changed_brush.preset->version == 2);
    CHECK(define(changed_brush.catalog, request).error == Error::stale_version);
    request = {"pattern-1", Kind::pattern, "Dots", "Geometry", "asset:other"};
    CHECK(define(shape.catalog, request).error == Error::id_conflict);
    auto changed = update(shape.catalog, {"pattern-1", 2, "Dots", "New", "asset:v3"});
    CHECK(changed.error == Error::none && changed.preset->id == "pattern-1" && changed.preset->version == 3);
    if (!changed.preset) return 1;
    CHECK(update(changed.catalog, {"pattern-1", 2, "Dots", "New", "asset:v3"}).error == Error::stale_version);
    CHECK(update(changed.catalog, {"missing", 1, "Dots", "New", "asset:v3"}).error == Error::invalid_input);
    request = {"pattern-2", Kind::pattern, "Grid", "Other", "asset:second"};
    auto second_pattern = define(changed.catalog, request);
    CHECK(second_pattern.error == Error::none);
    CHECK(update(second_pattern.catalog, {"pattern-1", 3, "Grid", "New", "asset:v3"}).error == Error::name_conflict);
    request = {"pattern-1", Kind::pattern, "Dots", "New", "asset:v4", CollisionPolicy::replace, "pattern-1", 2};
    CHECK(define(changed.catalog, request).error == Error::stale_version);
    auto broken = changed.catalog;
    broken.push_back(broken[0]);
    CHECK(define(broken, request).error == Error::invalid_catalog);
    broken = changed.catalog;
    broken[0].version = std::numeric_limits<std::uint64_t>::max();
    CHECK(update(broken, {broken[0].id, broken[0].version, "Dots", "New", "asset"}).error == Error::overflow);
    request.name = std::string("\xff", 1);
    CHECK(define(empty, request).error == Error::invalid_input);
    return failures ? 1 : 0;
}
