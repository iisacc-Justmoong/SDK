#include <ii3DScene>

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <vector>

using namespace ii::scene;
namespace {
void require(bool condition, std::string_view message) {
    if (!condition) throw std::runtime_error(std::string(message));
}

// All fixtures own their scene and mesh enclosures. These helpers only read
// detached snapshots and never create or access a window or a printer.
Transform translated(double x, double y, double z) {
    Transform result;
    result.matrix[3] = x; result.matrix[7] = y; result.matrix[11] = z;
    return result;
}
Object object(Id id, Bounds bounds, Transform transform = {}) {
    Object result;
    result.id = id; result.geometry = "mesh-" + std::to_string(id);
    result.bounds = bounds; result.local = transform;
    return result;
}
const Object& get(const Scene& scene, Id id) {
    for (const auto& item : scene.objects) if (item.id == id) return item;
    throw std::runtime_error("missing fixture object");
}
struct Box { std::array<double, 3> low, high; };
Box world_box(const Scene& scene, Id id) {
    const auto& node = get(scene, id);
    require(node.bounds.has_value(), "fixture bounds missing");
    const auto transform = world_transform(scene, id);
    require(transform.has_value(), "fixture world transform failed");
    Box result{{INFINITY, INFINITY, INFINITY}, {-INFINITY, -INFINITY, -INFINITY}};
    for (unsigned mask = 0; mask != 8; ++mask) {
        std::array<double, 3> p{};
        for (int axis = 0; axis != 3; ++axis)
            p[axis] = (mask & (1U << axis)) ? node.bounds->maximum[axis] : node.bounds->minimum[axis];
        for (int axis = 0; axis != 3; ++axis) {
            const auto& m = transform->matrix;
            const double value = m[4*axis] * p[0] + m[4*axis+1] * p[1] +
                                 m[4*axis+2] * p[2] + m[4*axis+3];
            result.low[axis] = std::min(result.low[axis], value);
            result.high[axis] = std::max(result.high[axis], value);
        }
    }
    return result;
}
bool separated(const Box& a, const Box& b, double gap) {
    constexpr double epsilon = 1e-9;
    return a.high[0] + gap <= b.low[0] + epsilon || b.high[0] + gap <= a.low[0] + epsilon ||
           a.high[2] + gap <= b.low[2] + epsilon || b.high[2] + gap <= a.low[2] + epsilon;
}
bool near(double a, double b) { return std::abs(a-b) < 1e-9; }
Scene fixture() {
    Scene scene;
    scene.objects.push_back(object(1, {{0,0,0},{2,3,2}}, translated(-10,4,-10)));
    scene.objects.push_back(object(2, {{0,0,0},{3,2,1}}, translated(20,2,20)));
    scene.objects.push_back(object(3, {{0,0,0},{2,1,2}}, translated(0,0,0)));
    return scene;
}
PackOnGround request(std::vector<Id> members) {
    return {std::move(members), {-2, 10, -2, 10}, 0, 0.5, 32, 100000};
}
} // namespace

int main() try {
    const auto original = fixture();
    const auto command = request({1, 2});
    auto result = apply(original, command);
    require(result.has_value(), "valid objects did not pack on the plate");
    require(result->scene.revision == original.revision + 1 && result->touched == std::vector<Id>({1,2}) &&
                result->removed.empty(), "packing did not publish one complete change");
    const auto a = world_box(result->scene, 1), b = world_box(result->scene, 2);
    const auto obstacle = world_box(result->scene, 3);
    require(near(a.low[1],0) && near(b.low[1],0), "selected objects did not reach the ground");
    for (const auto& box : {a,b})
        require(box.low[0] >= -2 && box.high[0] <= 10 && box.low[2] >= -2 && box.high[2] <= 10,
                "a packed object escaped the explicit plate");
    require(separated(a,b,0.5) && separated(a,obstacle,0.5) && separated(b,obstacle,0.5),
            "packed objects or an unselected obstacle overlap");
    require(get(result->scene,3).local.matrix == get(original,3).local.matrix &&
                get(result->scene,1).geometry == get(original,1).geometry &&
                get(result->scene,2).geometry == get(original,2).geometry,
            "packing changed an unselected object or mesh identity");
    const auto again = apply(original, command);
    require(again && get(again->scene,1).local.matrix == get(result->scene,1).local.matrix &&
                get(again->scene,2).local.matrix == get(result->scene,2).local.matrix,
            "the same owned input produced a different placement");

    Scene nested;
    Object parent; parent.id = 10; parent.kind = Kind::group;
    parent.local.matrix = {0,0,1,4, 0,1,0,6, -1,0,0,2, 0,0,0,1};
    nested.objects.push_back(parent);
    auto child = object(11, {{0,0,0},{2,1,1}}, translated(1,2,3)); child.parent = 10;
    nested.objects.push_back(child);
    const auto before = world_transform(nested,11);
    auto nested_result = apply(nested, request({11}));
    require(nested_result && near(world_box(nested_result->scene,11).low[1],0),
            "a selected child with a rotated parent could not be grounded");
    const auto after = world_transform(nested_result->scene,11);
    require(before && after && get(nested_result->scene,11).parent == 10,
            "packing changed the scene hierarchy");
    for (int row=0; row<3; ++row) for (int col=0; col<3; ++col)
        require(near(before->matrix[4*row+col],after->matrix[4*row+col]),
                "packing changed a world rotation or scale");
    require(!apply(nested, request({10,11})), "an ancestor and descendant were both accepted");
    auto whole_group = apply(nested, request({10}));
    require(whole_group && near(world_box(whole_group->scene,11).low[1],0) &&
                get(whole_group->scene,11).parent == 10,
            "a grouped subtree did not move as one unit");

    require(!apply(original, request({})), "an empty selection was accepted");
    require(!apply(original, request({1,1})), "duplicate selection was accepted");
    require(!apply(original, request({1,99})), "a missing object was accepted");
    auto narrow = request({1,2}); narrow.plate = {0,1,0,1};
    require(!apply(original,narrow), "objects escaped an insufficient plate");
    auto no_work = command; no_work.maximum_comparisons = 0;
    require(!apply(original,no_work), "an empty work allowance was ignored");
    auto no_nodes = command; no_nodes.maximum_nodes = 2;
    require(!apply(original,no_nodes), "the scene size allowance was ignored");
    auto invalid = command; invalid.clearance = std::numeric_limits<double>::infinity();
    require(!apply(original,invalid), "a nonfinite clearance was accepted");
    auto missing = fixture(); get(missing,3); missing.objects[2].bounds.reset();
    require(!apply(missing,command), "an obstacle with unknown bounds was ignored");
    auto singular = nested; singular.objects[0].local.matrix[0] = 0;
    singular.objects[0].local.matrix[2] = 0;
    require(!apply(singular,request({11})), "a singular parent was accepted");

    // Subtracting large world translations can reveal dimensions that were
    // lost when the original world bounds were rounded. A transaction must
    // reject the arrangement if it cannot still prove the result is safe.
    Scene rounded;
    rounded.objects.push_back(object(21, {{0,0,0},{1,1,1}}, translated(1e16,1,0)));
    rounded.objects.push_back(object(22, {{0,0,0},{1,1,1}}, translated(1e16,1,0)));
    auto precise = request({21,22}); precise.plate = {0,2,0,1}; precise.clearance = 0;
    const auto rounded_result = apply(rounded,precise);
    require(!rounded_result || separated(world_box(rounded_result->scene,21),
                                         world_box(rounded_result->scene,22),0),
            "floating-point cancellation published overlapping objects");
    require(get(original,1).local.matrix == translated(-10,4,-10).matrix && original.revision == 0,
            "a failed request mutated the input scene");
    std::cout << "GROUND_PACKING_CONTRACT_OK\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
