#include "vehicle_physics.hpp"

#include <bit>
#include <cmath>
#include <iostream>
#include <limits>
#include <numbers>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace research;
namespace {
void expect(bool valid, const char* label)
{
    if (!valid) throw std::runtime_error(label);
}

template<class Operation>
void rejects(Operation operation)
{
    try { operation(); }
    catch (const std::runtime_error&) { return; }
    throw std::runtime_error("Expected invalid input to be rejected");
}

void test_properties()
{
    expect(vehicle_property_names().size() == 7, "Known properties");
    const auto height = inspect_vehicle_property("axlesHardPointsY", 2.0f, "f!-0.25");
    expect(height.record == "spatial" && height.fields[0].offset == 4 && height.fields[0].value == -0.5f,
           "Hard-point scaling");
    const auto length = inspect_vehicle_property("axlesSuspensionLengths", 0.5f, "f!+0.50");
    expect(length.fields[0].offset == 0x20 && length.fields[0].value == 0.25f, "Length scaling");
    const auto spring = inspect_vehicle_property("axlesSpringsStrength", 3, "f!7");
    const auto damp = inspect_vehicle_property("axlesSpringsDampingCompressionRelaxation", 3, "f!7");
    expect(std::bit_cast<std::uint32_t>(spring.fields[0].value) == 0x40155555u, "Direct divide rounding");
    expect(damp.count == 2 && damp.fields[0].offset == 4 && damp.fields[1].offset == 8 &&
           std::bit_cast<std::uint32_t>(damp.fields[0].value) == 0x40155556u &&
           damp.fields[0].value == damp.fields[1].value, "Separate reciprocal and multiply rounding");
    const auto friction = inspect_vehicle_property("wheelsFriction", 1, "f!1.25");
    expect(friction.count == 2 && friction.fields[0].value == 1.25f && friction.fields[1].value == 2.5f, "Friction");
    const auto viscosity = inspect_vehicle_property("wheelsViscosityFriction", 1, "f!0.3");
    expect(viscosity.fields[0].offset == 0x10 && viscosity.fields[0].value == 0.3f, "Viscosity");
    const auto radians = inspect_vehicle_property("wheelsSlipAngle", 1, "f!90").fields[0].value;
    expect(std::abs(radians - std::numbers::pi_v<float> / 2) < 1e-6f, "Slip-angle factor");
    const auto initial_missing = inspect_initial_spring(2);
    expect(initial_missing[0].value == 25 && initial_missing[1].value == 1.5f && initial_missing[2].value == 1.5f,
           "Initial lookup fallbacks");
    const auto initial_set = inspect_initial_spring(3, "f!7", "f!7");
    expect(std::bit_cast<std::uint32_t>(initial_set[1].value) == 0x40155555u &&
           initial_set[1].value == initial_set[2].value, "Initial direct divide rounds differently from live damping");
    rejects([] { inspect_vehicle_property("axlesSpringsStrength", 0, "f!5"); });
    rejects([] { inspect_vehicle_property("axlesHardPointsY", 1, "f!nan"); });
    rejects([] { inspect_vehicle_property("axlesHardPointsY", 1, "f!+-1"); });
    rejects([] { inspect_vehicle_property("axlesHardPointsY", 1, "f!1 f!2"); });
    rejects([] { inspect_vehicle_property("unknown", 1, "f!1"); });
}

constexpr std::string_view example =
    "# synthetic fixture\nmass_kg=2\nspring_n_per_m=200\ndamping_n_s_per_m=0\n"
    "bump_height_m=0\nbump_duration_s=0\ninitial_displacement_m=0.02\n"
    "initial_velocity_m_per_s=0\nduration_s=1.001\nstep_s=0.002\n";

void test_profiles_and_rig()
{
    std::istringstream input{std::string(example)};
    auto profile = read_suspension_profile(input);
    const auto result = simulate_suspension(profile);
    expect(result.samples.size() == 502 && result.samples.back().time_s == profile.duration_s,
           "Exact final sample with a partial step");
    expect(std::abs(result.natural_frequency_hz - 10.0 / (2 * std::numbers::pi)) < 1e-12,
           "Natural frequency");
    expect(std::abs(result.static_sag_m - 0.0980665) < 1e-12, "Static sag");
    for (const auto& sample : result.samples) {
        const auto analytic = 0.02 * std::cos(10 * sample.time_s);
        expect(std::abs(sample.displacement_m - analytic) < 1e-8, "Undamped analytic solution");
    }
    profile.damping_n_s_per_m = 12;
    const auto damped = simulate_suspension(profile);
    double energy = std::numeric_limits<double>::infinity();
    for (const auto& sample : damped.samples) {
        const auto next = 0.5 * (profile.mass_kg * sample.velocity_m_per_s * sample.velocity_m_per_s +
                                 profile.spring_n_per_m * sample.displacement_m * sample.displacement_m);
        expect(next <= energy + 1e-13, "Free-decay energy increased");
        energy = next;
    }
    profile.bump_height_m = 0.025;
    profile.bump_duration_s = 0.2;
    profile.initial_displacement_m = 0;
    const auto driven = simulate_suspension(profile);
    expect(std::abs(driven.samples[50].road_m - 0.025) < 1e-12, "Analytic road peak");
    expect(std::abs(driven.samples[50].displacement_m) > 0.001 && driven.samples[100].road_m == 0,
           "Driven response and bump end");
    rejects([&] { auto invalid = profile; invalid.step_s = 0.1; simulate_suspension(invalid); });
    rejects([&] { auto invalid = profile; invalid.mass_kg = 0; simulate_suspension(invalid); });
    rejects([] { std::istringstream duplicate{std::string(example) + "mass_kg=1\n"}; read_suspension_profile(duplicate); });
    rejects([] { std::istringstream missing{"mass_kg=1"}; read_suspension_profile(missing); });
}
}

int main()
{
    try {
        test_properties();
        test_profiles_and_rig();
        std::cout << "Property transforms, SI profile, analytic oscillator, energy and bump tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
