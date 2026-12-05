#include "vehicle_physics.hpp"

#include <algorithm>
#include <bit>
#include <charconv>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <string>

namespace research {
namespace {

constexpr std::array<std::string_view, 7> property_names{
    "axlesHardPointsY", "axlesSuspensionLengths", "axlesSpringsStrength",
    "axlesSpringsDampingCompressionRelaxation", "wheelsFriction", "wheelsViscosityFriction", "wheelsSlipAngle"
};

std::string_view trim(std::string_view value)
{
    const auto first = value.find_first_not_of(" \t\r\n");
    return first == value.npos ? std::string_view{} : value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1);
}

template<class T>
T parse_number(std::string_view token)
{
    token = trim(token);
    if (token.starts_with('+')) {
        token.remove_prefix(1);
        if (token.starts_with('-')) throw std::runtime_error("Invalid sign on finite numeric value");
    }
    if (token.empty()) throw std::runtime_error("Missing numeric value");
    T number{};
    const auto end = token.data() + token.size();
    const auto [next, ec] = std::from_chars(token.data(), end, number);
    if (ec != std::errc{} || next != end || !std::isfinite(number))
        throw std::runtime_error("Expected one finite numeric value");
    return number;
}

void validate_scale(float scale)
{
    if (!std::isfinite(scale) || scale <= 0) throw std::runtime_error("Vehicle scale must be positive and finite");
}

float native_scalar(std::string_view encoded)
{
    if (!encoded.starts_with("f!")) throw std::runtime_error("Expected a native f! scalar token");
    return parse_number<float>(encoded.substr(2));
}

struct ProfileField {
    std::string_view name;
    double SuspensionProfile::*member;
};

constexpr std::array profile_fields{
    ProfileField{"mass_kg", &SuspensionProfile::mass_kg},
    ProfileField{"spring_n_per_m", &SuspensionProfile::spring_n_per_m},
    ProfileField{"damping_n_s_per_m", &SuspensionProfile::damping_n_s_per_m},
    ProfileField{"bump_height_m", &SuspensionProfile::bump_height_m},
    ProfileField{"bump_duration_s", &SuspensionProfile::bump_duration_s},
    ProfileField{"initial_displacement_m", &SuspensionProfile::initial_displacement_m},
    ProfileField{"initial_velocity_m_per_s", &SuspensionProfile::initial_velocity_m_per_s},
    ProfileField{"duration_s", &SuspensionProfile::duration_s},
    ProfileField{"step_s", &SuspensionProfile::step_s}
};

struct State {
    double displacement;
    double velocity;
};

State road_at(const SuspensionProfile& p, double time)
{
    if (!p.bump_height_m || time <= 0 || time >= p.bump_duration_s) return {};
    const auto pi = std::numbers::pi_v<double>;
    const auto phase = 2 * pi * (time / p.bump_duration_s);
    return {0.5 * p.bump_height_m * (1 - std::cos(phase)),
            (p.bump_height_m / p.bump_duration_s) * pi * std::sin(phase)};
}

State offset(State value, State derivative, double time)
{
    return {value.displacement + time * derivative.displacement, value.velocity + time * derivative.velocity};
}
}

std::span<const std::string_view> vehicle_property_names()
{
    return property_names;
}

PropertyResult inspect_vehicle_property(std::string_view key, float scale, std::string_view encoded)
{
    validate_scale(scale);
    const auto value = native_scalar(encoded);

    PropertyResult result{};
    if (key == "axlesHardPointsY" || key == "axlesSuspensionLengths")
        result = {"spatial", {{{key == "axlesHardPointsY" ? 0x04u : 0x20u, value * scale}, {}}}, 1};
    else if (key == "axlesSpringsStrength")
        result = {"spring", {{{0x00, value / scale}, {}}}, 1};
    else if (key == "axlesSpringsDampingCompressionRelaxation") {
        const auto stored = (1.0f / scale) * value;
        result = {"spring", {{{0x04, stored}, {0x08, stored}}}, 2};
    } else if (key == "wheelsFriction")
        result = {"wheel", {{{0x0c, value}, {0x14, value * 2.0f}}}, 2};
    else if (key == "wheelsViscosityFriction")
        result = {"wheel", {{{0x10, value}, {}}}, 1};
    else if (key == "wheelsSlipAngle")
        result = {"wheel", {{{0x18, value * std::bit_cast<float>(std::uint32_t(0x3c8efa35))}, {}}}, 1};
    else
        throw std::runtime_error("Unrecognized vehicle property");

    for (std::size_t i = 0; i < result.count; ++i)
        if (!std::isfinite(result.fields[i].value)) throw std::runtime_error("Vehicle transform exceeds finite binary32");
    return result;
}

std::array<PropertyField, 3> inspect_initial_spring(float scale, std::optional<std::string_view> strength,
                                                   std::optional<std::string_view> damping)
{
    validate_scale(scale);
    const auto scaled_strength = (strength ? native_scalar(*strength) : 50.0f) / scale;
    const auto scaled_damping = (damping ? native_scalar(*damping) : 3.0f) / scale;
    if (!std::isfinite(scaled_strength) || !std::isfinite(scaled_damping))
        throw std::runtime_error("Initial spring transform exceeds finite binary32");
    return {{{0x00, scaled_strength}, {0x04, scaled_damping}, {0x08, scaled_damping}}};
}

SuspensionProfile read_suspension_profile(std::istream& in)
{
    SuspensionProfile result{};
    std::array<bool, profile_fields.size()> present{};
    for (std::string line; std::getline(in, line);) {
        auto text = trim(std::string_view(line).substr(0, line.find('#')));
        if (text.empty()) continue;
        const auto equal = text.find('=');
        if (equal == text.npos) throw std::runtime_error("Expected profile name=value");
        const auto key = trim(text.substr(0, equal));
        const auto found = std::find_if(profile_fields.begin(), profile_fields.end(),
                                       [&](const auto& field) { return field.name == key; });
        if (found == profile_fields.end()) throw std::runtime_error("Unknown profile field " + std::string(key));
        const auto index = static_cast<std::size_t>(found - profile_fields.begin());
        if (present[index]) throw std::runtime_error("Duplicate profile field " + std::string(key));
        result.*(found->member) = parse_number<double>(text.substr(equal + 1));
        present[index] = true;
    }
    if (in.bad()) throw std::runtime_error("Could not read profile");
    for (std::size_t i = 0; i < present.size(); ++i)
        if (!present[i]) throw std::runtime_error("Missing profile field " + std::string(profile_fields[i].name));
    return result;
}

SuspensionResult simulate_suspension(const SuspensionProfile& p)
{
    for (const auto& field : profile_fields)
        if (!std::isfinite(p.*(field.member))) throw std::runtime_error("Non-finite profile field " + std::string(field.name));
    if (p.mass_kg <= 0 || p.spring_n_per_m <= 0 || p.damping_n_s_per_m < 0 ||
        p.duration_s <= 0 || p.step_s <= 0 || p.bump_duration_s < 0 || (p.bump_height_m && p.bump_duration_s <= 0))
        throw std::runtime_error("Invalid mass, spring, damping or time");
    const auto spring_rate = p.spring_n_per_m / p.mass_kg;
    const auto damping_rate = p.damping_n_s_per_m / p.mass_kg;
    const auto omega = std::sqrt(spring_rate);
    const auto sample_intervals = std::ceil(p.duration_s / p.step_s);
    if (!std::isfinite(spring_rate) || !std::isfinite(damping_rate) || !omega ||
        sample_intervals < 1 || sample_intervals > 1000000 ||
        p.step_s * std::max(omega, damping_rate) > 0.25 ||
        (p.bump_height_m && p.step_s / p.bump_duration_s > 0.05))
        throw std::runtime_error("Profile exceeds simulation resolution or sample budget");

    const auto steps = static_cast<std::size_t>(sample_intervals);
    SuspensionResult result{omega / (2 * std::numbers::pi), damping_rate / (2 * omega), 9.80665 / spring_rate, {}};
    if (!std::isfinite(result.static_sag_m) || !std::isfinite(result.damping_ratio))
        throw std::runtime_error("Suspension summary exceeds finite range");
    result.samples.reserve(steps + 1);
    State state{p.initial_displacement_m, p.initial_velocity_m_per_s};
    const auto derivative = [&](State s, double time) {
        const auto road = road_at(p, time);
        const auto acceleration = -spring_rate * (s.displacement - road.displacement) -
                                   damping_rate * (s.velocity - road.velocity);
        return State{s.velocity, acceleration};
    };
    double time = 0;
    for (std::size_t i = 0; ; ++i) {
        const auto k1 = derivative(state, time);
        if (!std::isfinite(state.displacement) || !std::isfinite(state.velocity) || !std::isfinite(k1.velocity))
            throw std::runtime_error("Suspension state exceeded finite range");
        result.samples.push_back({time, road_at(p, time).displacement, state.displacement, state.velocity, k1.velocity});
        if (time >= p.duration_s) break;
        const auto next = i + 1 >= steps ? p.duration_s : std::min(p.duration_s, double(i + 1) * p.step_s);
        const auto dt = next - time;
        const auto k2 = derivative(offset(state, k1, dt / 2), time + dt / 2);
        const auto k3 = derivative(offset(state, k2, dt / 2), time + dt / 2);
        const auto k4 = derivative(offset(state, k3, dt), next);
        state.displacement += dt / 6 * (k1.displacement + 2 * k2.displacement + 2 * k3.displacement + k4.displacement);
        state.velocity += dt / 6 * (k1.velocity + 2 * k2.velocity + 2 * k3.velocity + k4.velocity);
        time = next;
    }
    return result;
}

}
