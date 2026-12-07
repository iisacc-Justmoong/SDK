#pragma once
#include <cstdint>
#include <cstddef>
#include <array>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <vector>
namespace ii::render3d {
// All scene values are caller-owned snapshots in a common world coordinate system.
// Finite world-space position, displacement or direction.
struct Vec3 { double x{},y{},z{}; };
struct Vec2 { double u{},v{}; };
struct Color { double r{},g{},b{},a{1}; }; // linear straight alpha, components in [0,1]
// Texture pixels are linear, straight-alpha, top-to-bottom. UVs repeat in
// both directions and (0,0) addresses the top-left pixel. The snapshot owns
// all storage and the renderer retains no references after returning.
struct Texture { std::uint32_t width{},height{}; std::vector<Color> pixels; };
// Linear base-color multiplier; the optional index refers to snapshot textures.
// A flat diffuse model is used; metallic and specular effects are not implied.
enum class AlphaMode { blend, opaque, mask };
// Stable positions correspond to independently authored non-diffuse maps.
// The reference renderer interprets these maps with an explicit surface policy.
enum class AuxiliaryTexture : std::size_t {
    bump,specular_color,opacity,shininess,self_illumination,reflectivity,roughness,depth,count
};
struct Material {
    Color base_color;
    std::optional<std::uint32_t> base_color_texture;
    // Defaults preserve the original two-sided, alpha-blended API contract.
    bool double_sided=true;
    AlphaMode alpha_mode=AlphaMode::blend;
    double alpha_cutoff=0.5;
    std::array<std::optional<std::uint32_t>,static_cast<std::size_t>(AuxiliaryTexture::count)> auxiliary_textures{};
    double roughness=0.5;
};
// Three world-space vertices, a material index and corresponding finite UVs.
struct Triangle {
    Vec3 a,b,c; std::uint32_t material{}; std::array<Vec2,3> uv{};
    // The owner marks geometry with an editable UV map and active target.
    // Legacy color rendering ignores these flags.
    bool has_uv=false, paintable=true;
    // Optional world-space vertex normals for smooth paint falloff. Their
    // storage belongs to the snapshot; absent normals use the geometric face.
    // Existing diffuse color rendering continues to use its flat face normal.
    std::array<Vec3,3> normals{};
    bool has_vertex_normals=false;
};
// Direction points from a surface toward the light; intensity is nonnegative.
struct DirectionalLight { Vec3 direction; double intensity{}; };
// Perspective camera; near/far are distances along the forward camera axis.
struct Camera { Vec3 position{0,0,3},target{0,0,0},up{0,1,0}; double vertical_fov_degrees{45},near_plane{0.01},far_plane{1000}; };
// A complete value snapshot; no asset handle or borrowed device is retained.
// Surface-map rendering parameters are supplied by the owner. Height scales
// use world units; the two exponents bound the specular highlight response.
// Zero strengths retain the original diffuse-only rendering contract.
struct SurfaceMapPolicy {
    double bump_scale=0,depth_scale=0,specular_scale=0,minimum_exponent=1,maximum_exponent=1,reflection_scale=0;
};
struct Snapshot { Camera camera; std::vector<Triangle> triangles; std::vector<Material> materials; std::vector<DirectionalLight> lights; double ambient{}; Color background{0,0,0,1}; std::vector<Texture> textures; SurfaceMapPolicy surface_maps; };
// max_work bounds acceleration construction, actual ray traversal, shading,
// transparent-depth ordering, materials and decoded texture pixels.
struct Options { std::uint32_t width{},height{},samples{1}; std::uint64_t max_work{100000000}; };
// Linear, straight-alpha RGBA8 in top-to-bottom tightly packed rows.
struct Image { std::uint32_t width{},height{}; std::vector<std::uint8_t> rgba; };
// Surface orientation fades from full coverage at minimum to zero at maximum.
// Texture sampling requires both singular values of the UV-to-screen Jacobian
// to lie inside the explicit texels-per-output-pixel interval. A material
// without a texture uses the caller's prospective texture dimensions.
struct Paintability {
    double minimum_angle_degrees{},maximum_angle_degrees{};
    double minimum_texels_per_pixel{},maximum_texels_per_pixel{};
    std::uint32_t default_texture_width{},default_texture_height{};
    // Optional dimensions of the actual selected target map for each render
    // material. An empty list retains the base-color/default behavior.
    std::vector<std::array<std::uint32_t,2>> target_texture_dimensions;
};
struct Coverage { std::uint32_t width{},height{}; std::vector<std::uint8_t> alpha; };
// One visible, paintable hit of a caller-provided screen-space brush mask.
// UVs remain unwrapped so the owner can apply its texture addressing policy.
// Multiple hits can contribute at one pixel when surfaces are translucent.
struct ProjectionSample {
    std::uint32_t x{},y{};std::size_t triangle{};std::uint32_t material{};
    Vec2 uv,uv_dx,uv_dy;double coverage{};
};
struct ProjectionMask {
    // Row-major coverage in the same dimensions as Options; borrowed only
    // during execution. A zero byte skips that screen pixel completely.
    std::span<const std::uint8_t> coverage;
    std::size_t maximum_samples{};
};
// Failure categories distinguish invalid contracts, budgets and numeric errors.
enum class ErrorCode { invalid_argument, limit_exceeded, arithmetic_error };
// Owned, diagnostic error. No partial image is published on failure.
struct Error { ErrorCode code; std::string message; };
// Pure, deterministic CPU reference. No device, file, global or borrowed output;
// concurrent calls are safe when snapshots are not mutated by their owner.
[[nodiscard]] std::expected<Image,Error> render(const Snapshot&,const Options&);
// Calculate visible paintable-surface coverage without changing the scene.
// Alpha cutouts, transparent occlusion, sidedness, surface normals, UV
// sampling and antialiasing follow the same ray contract as color rendering.
[[nodiscard]] std::expected<Coverage,Error> paintable_coverage(const Snapshot&,const Options&,const Paintability&);
// Project only nonzero mask pixels onto visible paintable surfaces. Returned
// samples include occlusion, alpha, falloff and antialiasing weights; they
// never modify a texture or retain the input mask. The sample count and all
// ray/geometry work are bounded by caller-supplied limits. The owner decides
// how to merge deposits and publish texture/history changes.
[[nodiscard]] std::expected<std::vector<ProjectionSample>,Error> project_paint(
    const Snapshot&,const Options&,const Paintability&,const ProjectionMask&);

// Immutable inputs for depositing a projected stroke into a set of textures.
// Each material maps to an index in textures, or null when it is not targeted.
// The brush is a linear straight-alpha image in projection pixel coordinates;
// its RGB supplies color, while sample coverage already includes brush alpha.
// Texture addresses repeat, including at negative and unwrapped UVs.
struct TexturePaintRequest {
    std::uint32_t width{},height{};
    std::span<const Color> brush;
    std::span<const Texture> textures;
    std::span<const std::optional<std::uint32_t>> material_textures;
    std::span<const ProjectionSample> samples;
    bool erase=false;
    std::size_t maximum_touched_pixels{};
    std::uint64_t maximum_work{};
};
struct TexturePaintResult {std::vector<Texture> textures;bool changed=false;};
// Clip each projected pixel footprint against texture texels and combine all
// contributions before source-over or erase. This avoids holes when a screen
// pixel covers several texels and prevents overlapping antialiasing samples
// from repeatedly applying brush opacity. Input is never mutated or retained;
// limits cover input scans, footprint visits and distinct touched pixels.
[[nodiscard]] std::expected<TexturePaintResult,Error> paint_textures(const TexturePaintRequest&);
}
