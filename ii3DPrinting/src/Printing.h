#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
#include <expected>
#include <string>
#include <string_view>
#include <span>
#include <vector>
namespace ii::printing3d {
// Plain value data; the caller owns synchronization and the original mesh.
// A finite coordinate in the unit specified by the containing request.
struct Vec3 { double x{},y{},z{}; };
// Indexed triangle surface; distinct shared topology uses shared vertex indices.
struct Mesh { std::vector<Vec3> vertices; std::vector<std::array<std::uint32_t,3>> triangles; };
// Input units are never inferred. All output coordinates and device sizes are mm.
enum class Unit { millimetre, centimetre, metre, inch };
// device and placement_mm are in mm; limits bound allocations and the shell
// containment comparisons used to recognize enclosed cavities.
struct Request {
    Mesh mesh; Unit unit{Unit::millimetre}; Vec3 device,placement_mm;
    std::size_t max_vertices{10000000},max_triangles{20000000};
    std::size_t max_shell_tests{100000000};
};
// Artifact is an owned millimetre mesh suitable for an external encoder.
struct Artifact { Mesh mesh_mm; Vec3 minimum_mm,maximum_mm; };
// Stable rejection categories; see the paired contract for verification limits.
enum class ErrorCode { invalid_argument, limit_exceeded, invalid_mesh, open_or_nonmanifold, orientation, outside_device };
// Owned message explains the first failing validation condition.
struct Error { ErrorCode code; std::string message; };
// These views are borrowed only during validate_delivery; the host retains
// ownership of encoded bytes, names and the destination. No format is decoded.
enum class UpAxis { x,y,z };
struct DeliveryFile { std::string_view relative_path,content_type; std::span<const std::uint8_t> bytes; };
// Unit and axis describe the encoded coordinates, which may differ from the
// prepared millimetre/+Z artifact after an external encoder transforms them.
struct Delivery { std::string_view destination,main_file; Unit unit{Unit::millimetre}; UpAxis up_axis{UpAxis::z}; std::span<const DeliveryFile> files; std::size_t max_files{1024},max_bytes{256u*1024u*1024u}; };
// Summary owns no payload; validation does not transmit or retain any input.
struct DeliverySummary { std::size_t file_count{},byte_count{}; };
[[nodiscard]] std::expected<DeliverySummary,Error> validate_delivery(const Delivery&);
// Validates and prepares a single mesh without filesystem, printer or ambient
// access. Input is never modified; ownership of the returned artifact is local
// to the caller. Closed inward shells are accepted only when enclosed by a
// correctly oriented outer shell. Self-intersection and material printability
// are not certified.
[[nodiscard]] std::expected<Artifact,Error> prepare(const Request&);
}
