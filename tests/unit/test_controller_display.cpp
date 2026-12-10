// Unit tests: controller (LLR-014..LLR-018) and display output (LLR-019, LLR-020).

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

#include "config.hpp"
#include "controller.hpp"
#include "display_out.hpp"

using namespace aerovv::fsw;
namespace cfg = aerovv::fsw::cfg;

namespace {
constexpr double kT = cfg::kFramePeriod;
// Formula from LLR-015 (expected value written from the requirement).
double law(double e, double i, double q) {
    return cfg::kDeTrim - cfg::kKp * e - cfg::kKi * i + cfg::kKq * q;
}
}  // namespace

// Verifies: LLR-014
TEST(Controller, TC_025_Normal_clamp_inside_and_at_bounds) {
    EXPECT_EQ(clamp(0.1, -1.0, 1.0), 0.1);
    EXPECT_EQ(clamp(1.0, -1.0, 1.0), 1.0);
    EXPECT_EQ(clamp(-1.0, -1.0, 1.0), -1.0);
}

// Verifies: LLR-014
TEST(Controller, TC_026_Robustness_clamp_beyond_bounds) {
    EXPECT_EQ(clamp(1.0000001, -1.0, 1.0), 1.0);
    EXPECT_EQ(clamp(-1.0000001, -1.0, 1.0), -1.0);
    EXPECT_EQ(clamp(1e300, -1.0, 1.0), 1.0);
    EXPECT_EQ(clamp(-1e300, -1.0, 1.0), -1.0);
}

// Verifies: LLR-015
TEST(Controller, TC_027_Normal_normal_law_formula_and_signs) {
    double integral = 0.01;
    const double e = 0.02, q = 0.1;
    const double u = normal_law(0.07, 0.05, q, integral);
    EXPECT_NEAR(integral, 0.01 + e * kT, 1e-15);
    EXPECT_NEAR(u, law(e, 0.01 + e * kT, q), 1e-15);
    double i0 = 0.0;
    EXPECT_LT(normal_law(0.1, 0.0, 0.0, i0), cfg::kDeTrim);   // nose-up wanted -> below trim
    double i1 = 0.0;
    EXPECT_GT(normal_law(0.0, 0.0, 0.1, i1), cfg::kDeTrim);   // q > 0 increases command
}

// Verifies: LLR-015
TEST(Controller, TC_028_Robustness_normal_law_extreme_inputs_follow_formula) {
    double integral = 0.0;
    // Large error: the update would exceed the limit, so I stays 0 (LLR-016) and the
    // returned value is the formula with the old integral (limiting is LLR-018's job).
    const double u = normal_law(1.5, -1.5, 4.0, integral);
    EXPECT_EQ(integral, 0.0);
    EXPECT_NEAR(u, law(3.0, 0.0, 4.0), 1e-12);
}

// Verifies: LLR-016
TEST(Controller, TC_029_Normal_integrator_accumulates_within_limits) {
    double integral = 0.0;
    for (int i = 0; i < 10; ++i) {
        normal_law(0.06, 0.05, 0.0, integral);
    }
    EXPECT_NEAR(integral, 10 * 0.01 * kT, 1e-12);
}

// Verifies: LLR-016
TEST(Controller, TC_030_Robustness_integrator_boundary_just_inside_just_outside) {
    const double e = 1e-3, i_old = 0.0;
    const double i_new = i_old + e * kT;
    // q such that the candidate command sits 1e-9 inside / outside +DE_MAX
    const double q_in = (cfg::kDeMax - 1e-9 - (cfg::kDeTrim - cfg::kKp * e - cfg::kKi * i_new)) / cfg::kKq;
    const double q_out = (cfg::kDeMax + 1e-9 - (cfg::kDeTrim - cfg::kKp * e - cfg::kKi * i_new)) / cfg::kKq;
    double a = i_old;
    normal_law(e, 0.0, q_in, a);
    EXPECT_NEAR(a, i_new, 1e-15);  // inside: updated
    double b = i_old;
    normal_law(e, 0.0, q_out, b);
    EXPECT_EQ(b, i_old);           // outside: unchanged
}

// Verifies: LLR-017
TEST(Controller, TC_031_Normal_degraded_law_inside_band) {
    const double e = 0.05;
    EXPECT_NEAR(degraded_law(0.1, 0.05), cfg::kDeTrim - cfg::kKpDegraded * e, 1e-15);
    EXPECT_EQ(degraded_law(0.05, 0.05), cfg::kDeTrim);
}

// Verifies: LLR-017
TEST(Controller, TC_032_Robustness_degraded_law_clamped_to_band) {
    EXPECT_EQ(degraded_law(1.5, -1.5), cfg::kDeTrim - cfg::kDegradedLimit);
    EXPECT_EQ(degraded_law(-1.5, 1.5), cfg::kDeTrim + cfg::kDegradedLimit);
}

// Verifies: LLR-018
TEST(Controller, TC_033_Normal_compute_command_selects_law_per_mode) {
    double i1 = 0.0, i2 = 0.0;
    EXPECT_EQ(compute_command(Mode::Normal, 0.07, 0.05, 0.1, i1), normal_law(0.07, 0.05, 0.1, i2));
    EXPECT_EQ(compute_command(Mode::Degraded, 0.07, 0.05, 0.1, i1), degraded_law(0.07, 0.05));
    EXPECT_EQ(compute_command(Mode::Fallback, 0.07, 0.05, 0.1, i1), cfg::kDeTrim);
}

// Verifies: LLR-018
TEST(Controller, TC_034_Robustness_compute_command_limited_in_every_mode) {
    for (const Mode m : {Mode::Normal, Mode::Degraded, Mode::Fallback}) {
        for (const double e : {-3.0, 3.0}) {
            for (const double q : {-4.3, 4.3}) {
                double integral = 0.0;
                const double u = compute_command(m, e, 0.0, q, integral);
                EXPECT_LE(u, cfg::kDeMax);
                EXPECT_GE(u, -cfg::kDeMax);
            }
        }
    }
    double integral = 0.0;
    EXPECT_EQ(compute_command(Mode::Normal, 1.5, -1.5, 4.0, integral), -cfg::kDeMax);
    EXPECT_EQ(compute_command(Mode::Fallback, 1.5, -1.5, 4.0, integral), cfg::kDeTrim);
}

// Verifies: LLR-025
TEST(Controller, TC_051_Normal_rate_limit_passes_small_changes) {
    EXPECT_EQ(rate_limit(-0.10, -0.1343), -0.10);                 // change 0.0343 < limit
    EXPECT_EQ(rate_limit(-0.1343, -0.1343), -0.1343);             // no change
    EXPECT_EQ(rate_limit(0.2, 0.2 + 0.03), 0.2);                  // small decrease
    EXPECT_EQ(rate_limit(0.5, 0.4), 0.4 + cfg::kCmdRateStep);     // larger increase is limited
}

// Verifies: LLR-025
TEST(Controller, TC_052_Robustness_rate_limit_boundaries_and_full_reversal) {
    const double s = cfg::kCmdRateStep;
    EXPECT_EQ(rate_limit(0.1 + s, 0.1), 0.1 + s);                 // exactly +limit: unchanged
    EXPECT_EQ(rate_limit(0.1 - s, 0.1), 0.1 - s);                 // exactly -limit: unchanged
    EXPECT_EQ(rate_limit(std::nextafter(0.1 + s, 1.0), 0.1), 0.1 + s);  // just beyond
    EXPECT_EQ(rate_limit(-cfg::kDeMax, cfg::kDeMax), cfg::kDeMax - s);
    double u = -cfg::kDeMax;
    int steps = 0;
    while (u < cfg::kDeMax) {                                     // full-range reversal
        const double next = rate_limit(cfg::kDeMax, u);
        EXPECT_LE(next - u, s + 1e-15);
        EXPECT_LE(next, cfg::kDeMax);                             // no overshoot
        u = next;
        ++steps;
    }
    EXPECT_EQ(steps, 45);
}

// Verifies: LLR-019
TEST(Display, TC_035_Normal_mode_and_source_copied) {
    const DisplayOutput d = make_display(Mode::Degraded, FaultSource::PitchRate, true, 0.05, false);
    EXPECT_EQ(d.mode, Mode::Degraded);
    EXPECT_EQ(d.fault_source, FaultSource::PitchRate);
}

// Verifies: LLR-019
TEST(Display, TC_036_Robustness_every_mode_and_source_value) {
    for (int m = 0; m < 3; ++m) {
        for (int s = 0; s < 4; ++s) {
            const DisplayOutput d = make_display(static_cast<Mode>(m), static_cast<FaultSource>(s), false, 0.0, true);
            EXPECT_EQ(d.mode, static_cast<Mode>(m));
            EXPECT_EQ(d.fault_source, static_cast<FaultSource>(s));
        }
    }
}

// Verifies: LLR-020
TEST(Display, TC_037_Normal_valid_pitch_shown) {
    const DisplayOutput d = make_display(Mode::Normal, FaultSource::None, true, 0.0612, false);
    EXPECT_TRUE(d.pitch_valid);
    EXPECT_EQ(d.pitch, 0.0612);
    EXPECT_FALSE(d.pitch_fail);
}

// Verifies: LLR-020
TEST(Display, TC_038_Robustness_rejected_or_latched_pitch_removed) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    for (const auto& [accepted, latched] : {std::pair{false, false}, std::pair{true, true}, std::pair{false, true}}) {
        const DisplayOutput d = make_display(Mode::Fallback, FaultSource::PitchAttitude, accepted, nan, latched);
        EXPECT_FALSE(d.pitch_valid);
        EXPECT_EQ(d.pitch, 0.0);   // the NaN sample is never copied
        EXPECT_TRUE(d.pitch_fail);
    }
}
