#pragma once

#include <array>
#include <cstdint>
#include <istream>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace research {

struct PropertyField {
    std::uint32_t offset;
    float value;
};

struct PropertyResult {
    std::string_view record;
    std::array<PropertyField, 2> fields;
    std::size_t count;
};

std::span<const std::string_view> vehicle_property_names();
PropertyResult inspect_vehicle_property(std::string_view key, float scale, std::string_view encoded);
std::array<PropertyField, 3> inspect_initial_spring(float scale,
    std::optional<std::string_view> strength = {}, std::optional<std::string_view> damping = {});

struct SuspensionProfile {
    double mass_kg;
    double spring_n_per_m;
    double damping_n_s_per_m;
    double bump_height_m;
    double bump_duration_s;
    double initial_displacement_m;
    double initial_velocity_m_per_s;
    double duration_s;
    double step_s;
};

struct SuspensionSample {
    double time_s;
    double road_m;
    double displacement_m;
    double velocity_m_per_s;
    double acceleration_m_per_s2;
};

struct SuspensionResult {
    double natural_frequency_hz;
    double damping_ratio;
    double static_sag_m;
    std::vector<SuspensionSample> samples;
};

SuspensionProfile read_suspension_profile(std::istream& in);
SuspensionResult simulate_suspension(const SuspensionProfile& settings);

}
