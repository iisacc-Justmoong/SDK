#pragma once
#include <cstdint>
#include <expected>
#include <string>
#include <vector>
namespace ii::render3d {
// All scene values are caller-owned snapshots in a common world coordinate system.
// Finite world-space position, displacement or direction.
struct Vec3 { double x{},y{},z{}; };
struct Color { double r{},g{},b{},a{1}; }; // linear straight alpha, components in [0,1]
// Flat linear base color; no texture or specular model is implied.
struct Material { Color base_color; };
// Three world-space vertices and a zero-based snapshot material index.
struct Triangle { Vec3 a,b,c; std::uint32_t material{}; };
// Direction points from a surface toward the light; intensity is nonnegative.
struct DirectionalLight { Vec3 direction; double intensity{}; };
// Perspective camera; near/far are distances along the forward camera axis.
struct Camera { Vec3 position{0,0,3},target{0,0,0},up{0,1,0}; double vertical_fov_degrees{45},near_plane{0.01},far_plane{1000}; };
// A complete value snapshot; no asset handle or borrowed device is retained.
struct Snapshot { Camera camera; std::vector<Triangle> triangles; std::vector<Material> materials; std::vector<DirectionalLight> lights; double ambient{}; Color background{0,0,0,1}; };
// max_work bounds width*height*samples*max(1, triangle count + light count)
// and separately bounds the material count.
struct Options { std::uint32_t width{},height{},samples{1}; std::uint64_t max_work{100000000}; };
// Linear, straight-alpha RGBA8 in top-to-bottom tightly packed rows.
struct Image { std::uint32_t width{},height{}; std::vector<std::uint8_t> rgba; };
// Failure categories distinguish invalid contracts, budgets and numeric errors.
enum class ErrorCode { invalid_argument, limit_exceeded, arithmetic_error };
// Owned, diagnostic error. No partial image is published on failure.
struct Error { ErrorCode code; std::string message; };
// Pure, deterministic CPU reference. No device, file, global or borrowed output;
// concurrent calls are safe when snapshots are not mutated by their owner.
[[nodiscard]] std::expected<Image,Error> render(const Snapshot&,const Options&);
}
