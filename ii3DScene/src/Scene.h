#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <variant>
#include <vector>

// The 3D value graph is independent of iiSDKCore's stateful ii::scene::Scene.
// A distinct namespace lets clients include and use both APIs in one program.
namespace ii::scene3d {
// IDs are supplied and owned by the application; zero denotes no parent.
using Id = std::uint64_t;
// A finite affine transform: row-major storage, column vectors and +Y up.
struct Transform { std::array<double,16> matrix{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}; };
// A caller-supplied local-space enclosure, not a mesh or a promise of tightness.
struct Bounds { std::array<double,3> minimum{}, maximum{}; };
// Groups are hierarchy containers and never own geometry.
enum class Kind { object, group };
// The application owns the referenced geometry; an empty ID means no geometry.
struct Object { Id id{}, parent{}; Kind kind{Kind::object}; Transform local; std::string geometry; std::optional<Bounds> bounds; };
// Surface IDs are opaque and interpreted by the application/painting provider.
struct SurfaceTarget { Id object{}; std::string geometry, surface; std::uint32_t material_slot{}, uv_set{}; };
// A self-contained snapshot; callers synchronize concurrent access and retention.
struct Scene { std::uint64_t revision{}; std::vector<Object> objects; std::vector<SurfaceTarget> paint_targets; };
// Commands carry data only; the caller owns IDs, lifetime and execution order.
// Insert a caller-assigned node; parent must already exist.
struct Insert { Object object; };
struct Erase { Id id{}; }; // removes the full subtree and its painting targets
// Replace a node-local affine transform; descendant world transforms change.
struct SetTransform { Id id{}; Transform local; };
// Replace the opaque asset and enclosure; a changed asset ID invalidates targets.
struct SetGeometry { Id id{}; std::string geometry; std::optional<Bounds> bounds; };
// Move a subtree; preservation fails if the new parent is singular.
struct Reparent { Id id{}, parent{}; bool preserve_world{true}; };
// Add an empty group above two or more unique siblings without merging geometry.
struct Group { Id id{}; std::vector<Id> members; };
// Delete a group, transferring its local transform into each direct child.
struct Ungroup { Id id{}; };
// Translate a subtree so its supplied world-space bounding enclosure touches Y.
struct Ground { Id id{}; double height{}; };
// A caller-owned finite X/Z plate. Coordinates use the same world units as
// the scene; neither a device nor any ambient print settings are consulted.
struct GroundPlate { double minimum_x{}, maximum_x{}, minimum_z{}, maximum_z{}; };
// Pack the selected non-overlapping subtrees as one transaction. The caller
// grants finite scene and comparison budgets, keeps the request alive until
// return, and publishes or discards the returned detached scene. Unselected
// geometry acts as an obstacle; missing bounds or a failed search is an error.
// Packing translates roots without changing hierarchy, rotation, scale or
// asset ownership. It does not guarantee a globally optimal arrangement.
struct PackOnGround {
    std::vector<Id> members;
    GroundPlate plate;
    double height{}, clearance{};
    std::size_t maximum_nodes{}, maximum_comparisons{};
};
// Atomically replace the selection; each target must match an extant asset.
struct SetPaintTargets { std::vector<SurfaceTarget> targets; };
using Command = std::variant<Insert,Erase,SetTransform,SetGeometry,Reparent,Group,Ungroup,Ground,SetPaintTargets,PackOnGround>;
// Codes are stable categories; message gives a human-readable failure reason.
enum class ErrorCode { invalid_scene, invalid_argument, missing_object, duplicate_id, cycle, singular_transform, missing_bounds, limit_exceeded };
struct Error { ErrorCode code; std::string message; };
// touched includes directly changed objects and parents whose children changed;
// removed includes deleted IDs. The host invalidates descendants after an
// ancestor transform changes. Both lists are owned by the returned change.
struct Change { Scene scene; std::vector<Id> touched, removed; };
// Pure transaction: no I/O, ambient state or borrowed output. On failure input
// remains untouched. Concurrent calls are safe when input is not mutated.
[[nodiscard]] std::expected<Change,Error> apply(const Scene&, const Command&);
// Resolve one object's world transform after validating the input hierarchy.
// It performs no mutation or external access and returns missing/overflow errors.
[[nodiscard]] std::expected<Transform,Error> world_transform(const Scene&, Id);
}

// Source migration aid for clients that do not use iiSDKCore's scene API.
// The old alias is deliberately opt-in because it cannot coexist with that API.
#if defined(II3DSCENE_ENABLE_LEGACY_NAMESPACE)
namespace ii { namespace scene = scene3d; }
#endif
