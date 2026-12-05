#include "route_compiler.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <istream>
#include <locale>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace research {
namespace {

constexpr std::size_t max_points = 512;
constexpr double epsilon = 0.000001;

RoutePosition tangent(RoutePosition a, RoutePosition b)
{
    const auto length = std::hypot(b.x - a.x, b.z - a.z);
    if (length < epsilon) throw std::runtime_error("Adjacent route points coincide in XZ");
    return {(b.x - a.x) / length, 0, (b.z - a.z) / length};
}

double cross(RoutePosition a, RoutePosition b, RoutePosition c)
{
    return (b.x - a.x) * (c.z - a.z) - (b.z - a.z) * (c.x - a.x);
}

int side(double x) { return (x > epsilon) - (x < -epsilon); }

bool on_segment(RoutePosition a, RoutePosition b, RoutePosition p)
{
    return p.x >= std::min(a.x, b.x) - epsilon && p.x <= std::max(a.x, b.x) + epsilon &&
           p.z >= std::min(a.z, b.z) - epsilon && p.z <= std::max(a.z, b.z) + epsilon;
}

bool intersects(RoutePosition a, RoutePosition b, RoutePosition c, RoutePosition d)
{
    const auto ab_c = side(cross(a, b, c)), ab_d = side(cross(a, b, d));
    const auto cd_a = side(cross(c, d, a)), cd_b = side(cross(c, d, b));
    return (ab_c * ab_d < 0 && cd_a * cd_b < 0) ||
        (!ab_c && on_segment(a, b, c)) || (!ab_d && on_segment(a, b, d)) ||
        (!cd_a && on_segment(c, d, a)) || (!cd_b && on_segment(c, d, b));
}

void check_ring(std::span<const RoutePosition> ring)
{
    for (std::size_t i = 0; i < ring.size(); ++i) {
        const auto next = (i + 1) % ring.size();
        for (std::size_t j = i + 2; j < ring.size(); ++j) {
            const auto end = (j + 1) % ring.size();
            if (end != i && intersects(ring[i], ring[next], ring[j], ring[end]))
                throw std::runtime_error("Route intersects itself in XZ");
        }
    }
}

void write_gate(const RouteGate& gate, std::ostream& out)
{
    out << "{\"center\":[" << gate.center.x << ',' << gate.center.y << ',' << gate.center.z
        << "],\"forward\":[" << gate.forward.x << ",0," << gate.forward.z
        << "],\"half_width_m\":" << gate.half_width << ",\"distance_m\":" << gate.distance << '}';
}
}

std::vector<RoutePoint> read_route(std::istream& in)
{
    std::vector<RoutePoint> result;
    unsigned line_number = 0;
    for (std::string line; std::getline(in, line);) {
        ++line_number;
        if (const auto comment = line.find('#'); comment != line.npos) line.resize(comment);
        std::istringstream fields(line);
        fields.imbue(std::locale::classic());
        if (fields >> std::ws && fields.eof()) continue;
        RoutePoint point{};
        std::string marker, extra;
        if (!(fields >> point.position.x >> point.position.y >> point.position.z >> point.width >> marker) ||
            (fields >> extra)) throw std::runtime_error("Expected x y z width marker at line " + std::to_string(line_number));
        if (marker == "start") point.marker = RouteMarker::start;
        else if (marker == "checkpoint") point.marker = RouteMarker::checkpoint;
        else if (marker == "road") point.marker = RouteMarker::road;
        else throw std::runtime_error("Unknown marker at line " + std::to_string(line_number));
        if (result.size() == max_points) throw std::runtime_error("Too many route points");
        result.push_back(point);
    }
    if (in.bad()) throw std::runtime_error("Could not read route");
    return result;
}

CompiledRoute compile_route(std::span<const RoutePoint> points)
{
    if (points.size() < 3 || points.size() > max_points || points.front().marker != RouteMarker::start)
        throw std::runtime_error("Expected a closed route with 3–512 points and start as the first marker");
    if (std::ranges::count(points, RouteMarker::start, &RoutePoint::marker) != 1 ||
        !std::ranges::count(points, RouteMarker::checkpoint, &RoutePoint::marker))
        throw std::runtime_error("Route needs exactly one start and at least one checkpoint");

    std::vector<RoutePosition> center, left, right;
    for (const auto& point : points) {
        const auto p = point.position;
        if (!(std::abs(p.x) <= 1e6 && std::abs(p.y) <= 1e6 && std::abs(p.z) <= 1e6 &&
              point.width >= 0.01 && point.width <= 1000))
            throw std::runtime_error("Invalid route position or width");
        center.push_back(p);
    }
    check_ring(center);
    CompiledRoute result{};
    const auto n = points.size();
    std::vector<double> distances;
    for (std::size_t i = 0; i < n; ++i) {
        const auto p = center[i], prev = center[(i + n - 1) % n], next = center[(i + 1) % n];
        const auto before = tangent(prev, p), after = tangent(p, next);
        const auto sum_x = before.x + after.x, sum_z = before.z + after.z;
        const auto heading = tangent({}, {sum_x, 0, sum_z});
        const auto projection = heading.x * after.x + heading.z * after.z;
        if (projection < 0.25) throw std::runtime_error("Route corner exceeds the miter limit");
        const auto half = points[i].width / 2;
        const auto extension = half / projection;
        left.push_back({p.x - heading.z * extension, p.y, p.z + heading.x * extension});
        right.push_back({p.x + heading.z * extension, p.y, p.z - heading.x * extension});
        if (points[i].marker == RouteMarker::start) result.start = {p, after, half, result.length_m};
        if (points[i].marker == RouteMarker::checkpoint) result.checkpoints.push_back({p, heading, extension, result.length_m});
        distances.push_back(result.length_m);
        result.length_m += std::hypot(next.x - p.x, next.y - p.y, next.z - p.z);
    }
    check_ring(left);
    check_ring(right);
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = 0; j < n; ++j)
            if (intersects(left[i], left[(i + 1) % n], right[j], right[(j + 1) % n]))
                throw std::runtime_error("Route edges overlap");

    for (std::size_t i = 0; i <= n; ++i) {
        const auto s = i == n ? result.length_m : distances[i];
        result.vertices.push_back({left[i % n], 0, s});
        result.vertices.push_back({right[i % n], 1, s});
        if (i == n) continue;
        const auto next = (i + 1) % n;
        if (cross(left[i], left[next], right[i]) >= -epsilon ||
            cross(right[i], left[next], right[next]) >= -epsilon)
            throw std::runtime_error("Route width folds or collapses a road segment");
        const auto v = static_cast<std::uint32_t>(i * 2);
        result.triangles.push_back({v, v + 2, v + 1});
        result.triangles.push_back({v + 1, v + 2, v + 3});
    }
    return result;
}

void write_route_obj(const CompiledRoute& route, std::ostream& out)
{
    out << std::setprecision(12) << "o TrackStudio_Route\n";
    for (const auto& v : route.vertices) out << "v " << v.position.x << ' ' << v.position.y << ' ' << v.position.z << '\n';
    for (const auto& v : route.vertices) out << "vt " << v.u << ' ' << v.v << '\n';
    for (const auto& face : route.triangles) {
        out << 'f';
        for (const auto index : face) out << ' ' << index + 1 << '/' << index + 1;
        out << '\n';
    }
    if (!out) throw std::runtime_error("Could not write route OBJ");
}

void write_route_layout(const CompiledRoute& route, std::ostream& out)
{
    out << std::setprecision(12) << "{\n  \"format\":\"trackstudio-research-route-v1\",\n  \"length_m\":"
        << route.length_m << ",\n  \"start\":";
    write_gate(route.start, out);
    out << ",\n  \"checkpoints\":[";
    bool first = true;
    for (const auto& gate : route.checkpoints) {
        if (!first) out << ',';
        first = false;
        out << "\n    ";
        write_gate(gate, out);
    }
    out << "\n  ]\n}\n";
    if (!out) throw std::runtime_error("Could not write route layout");
}

void write_trackstudio_project(const CompiledRoute& route, std::ostream& out)
{
    constexpr int side_count = 129;
    constexpr int extent = 128;
    constexpr double spacing = 2;
    std::array<double, side_count * side_count> height{};
    std::array<unsigned, side_count * side_count> material{};
    const auto grid = [&](double coordinate) { return (coordinate + extent) / spacing; };
    const auto cell = [](int x, int z) { return static_cast<std::size_t>(z * side_count + x); };
    const auto in_grid = [&](RoutePosition p) {
        return std::abs(p.x) <= extent && std::abs(p.z) <= extent && std::abs(p.y) <= 100;
    };
    for (const auto& vertex : route.vertices)
        if (!in_grid(vertex.position)) throw std::runtime_error("Route exceeds the TrackStudio terrain grid");
    for (const auto& triangle : route.triangles) {
        const auto a = route.vertices.at(triangle[0]).position;
        const auto b = route.vertices.at(triangle[1]).position;
        const auto c = route.vertices.at(triangle[2]).position;
        const auto denom = cross(a, b, c);
        if (std::abs(denom) <= epsilon) throw std::runtime_error("Route contains a degenerate triangle");
        for (int z = static_cast<int>(std::ceil(grid(std::min({a.z, b.z, c.z}))));
             z <= static_cast<int>(std::floor(grid(std::max({a.z, b.z, c.z})))); ++z) {
            for (int x = static_cast<int>(std::ceil(grid(std::min({a.x, b.x, c.x}))));
                 x <= static_cast<int>(std::floor(grid(std::max({a.x, b.x, c.x})))); ++x) {
                const RoutePosition p{x * spacing - extent, 0, z * spacing - extent};
                const auto wa = cross(b, c, p) / denom, wb = cross(c, a, p) / denom;
                const auto wc = 1 - wa - wb;
                if (wa < -epsilon || wb < -epsilon || wc < -epsilon) continue;
                height[cell(x, z)] = std::clamp(wa * a.y + wb * b.y + wc * c.y, -100.0, 100.0);
                material[cell(x, z)] = 1;
            }
        }
    }
    const auto ground = [&](RoutePosition p) {
        const auto x = std::min(side_count - 2, int(grid(p.x))), z = std::min(side_count - 2, int(grid(p.z)));
        const auto u = grid(p.x) - x, v = grid(p.z) - z;
        const auto a = height[cell(x, z)], b = height[cell(x + 1, z)];
        const auto c = height[cell(x, z + 1)], d = height[cell(x + 1, z + 1)];
        return u + v <= 1 ? a + (b - a) * u + (c - a) * v : d + (c - d) * (1 - u) + (b - d) * (1 - v);
    };
    if (!std::ranges::count(material, 1u)) throw std::runtime_error("Route covers no TrackStudio terrain samples");
    const auto write_marker = [&](const char* type, const std::string& name, const RouteGate& gate) {
        const auto p = gate.center;
        if (!in_grid(p) || !std::isfinite(gate.forward.x) || !std::isfinite(gate.forward.z))
            throw std::runtime_error("Route marker exceeds the TrackStudio terrain grid");
        out << std::quoted(type) << ' ' << std::quoted(name) << ' ' << p.x << ' ' << ground(p) << ' ' << p.z
            << ' ' << std::atan2(gate.forward.x, gate.forward.z) << " \"\"\n";
    };
    out << std::setprecision(9) << "TSMAP 2\n\"\" \"\"\n\"\"\n";
    for (const auto sample : height) out << sample << ' ';
    out << '\n';
    for (const auto sample : material) out << sample << ' ';
    out << '\n' << route.checkpoints.size() + 1 << '\n';
    write_marker("spawn", "Start", route.start);
    for (std::size_t i = 0; i < route.checkpoints.size(); ++i)
        write_marker("checkpoint", "Checkpoint " + std::to_string(i + 1), route.checkpoints[i]);
    if (!out) throw std::runtime_error("Could not write TrackStudio project");
}
}
