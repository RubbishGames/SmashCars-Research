#pragma once

#include <array>
#include <cstdint>
#include <iosfwd>
#include <span>
#include <vector>

namespace research {

struct RoutePosition { double x, y, z; };
enum class RouteMarker { road, start, checkpoint };
struct RoutePoint { RoutePosition position; double width; RouteMarker marker; };
struct RouteVertex { RoutePosition position; double u, v; };
struct RouteGate { RoutePosition center, forward; double half_width, distance; };

struct CompiledRoute {
    std::vector<RouteVertex> vertices;
    std::vector<std::array<std::uint32_t, 3>> triangles;
    RouteGate start;
    std::vector<RouteGate> checkpoints;
    double length_m;
};

std::vector<RoutePoint> read_route(std::istream& in);
CompiledRoute compile_route(std::span<const RoutePoint> points);
void write_route_obj(const CompiledRoute& route, std::ostream& out);
void write_route_layout(const CompiledRoute& route, std::ostream& out);
void write_trackstudio_project(const CompiledRoute& route, std::ostream& out);

}
