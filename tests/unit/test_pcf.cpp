// Software integration tests: PCF frame executive (LLR-004..006, LLR-011, LLR-021, LLR-022, LLR-023).
// These drive Pcf::step frame by frame with an ideal actuator (position = previous
// command) unless a test says otherwise.

#include <gtest/gtest.h>

#include <cstdint>
#include <cmath>
#include <limits>

#include "config.hpp"
#include "pcf.hpp"

using namespace aerovv::fsw;
namespace cfg = aerovv::fsw::cfg;

namespace {

struct Frame {
    std::uint32_t seq = 1U;
    bool theta_valid = true;
    bool q_valid = true;
};

// One frame with healthy sensors at trim; position equals last frame's command.
FswOutputs run_frame(Pcf& pcf, const Frame& f, double theta = cfg::kThetaTrim) {
    const FswInputs in{cfg::kThetaTrim, SensorSample{theta, f.theta_valid, f.seq},
                       SensorSample{0.0, f.q_valid, f.seq}, pcf.state().de_cmd_prev};
    return pcf.step(in);
}

}  // namespace

// Verifies: LLR-011
TEST(Pcf, TC_039_Normal_healthy_actuator_never_confirms_elevator_fault) {
    Pcf pcf;
    for (std::uint32_t k = 1U; k <= 200U; ++k) {
        const FswOutputs o = run_frame(pcf, Frame{k, true, true});
        EXPECT_EQ(o.display.mode, Mode::Normal);
    }
}

// Verifies: LLR-011
TEST(Pcf, TC_040_Robustness_miscompare_needs_four_consecutive_frames) {
    Pcf pcf;
    const double far = cfg::kDeTrim + cfg::kMiscompareThreshold + 0.01;  // beyond threshold
    auto step_with_pos = [&](std::uint32_t k, double pos) {
        const FswInputs in{cfg::kThetaTrim, {cfg::kThetaTrim, true, k}, {0.0, true, k}, pos};
        return pcf.step(in);
    };
    EXPECT_EQ(step_with_pos(1U, far).display.mode, Mode::Normal);
    EXPECT_EQ(step_with_pos(2U, far).display.mode, Mode::Normal);
    EXPECT_EQ(step_with_pos(3U, pcf.state().de_cmd_prev).display.mode, Mode::Normal);  // resets
    EXPECT_EQ(step_with_pos(4U, far).display.mode, Mode::Normal);
    EXPECT_EQ(step_with_pos(5U, far).display.mode, Mode::Normal);
    EXPECT_EQ(step_with_pos(6U, far).display.mode, Mode::Normal);                      // third in a row
    const FswOutputs o = step_with_pos(7U, far);                                       // fourth in a row
    EXPECT_EQ(o.display.mode, Mode::Fallback);
    EXPECT_EQ(o.display.fault_source, FaultSource::Elevator);
}

// Verifies: LLR-021
TEST(Pcf, TC_041_Normal_theta_latch_set_on_confirmation) {
    Pcf pcf;
    run_frame(pcf, Frame{1U, true, true});
    EXPECT_FALSE(pcf.state().theta_latch);
    run_frame(pcf, Frame{2U, false, true});
    EXPECT_FALSE(pcf.state().theta_latch);  // one rejected frame: not confirmed
    run_frame(pcf, Frame{3U, false, true});
    EXPECT_TRUE(pcf.state().theta_latch);
}

// Verifies: LLR-021
TEST(Pcf, TC_042_Robustness_theta_latch_survives_valid_samples_cleared_by_reset) {
    Pcf pcf;
    run_frame(pcf, Frame{1U, false, true});
    run_frame(pcf, Frame{2U, false, true});
    for (std::uint32_t k = 3U; k < 50U; ++k) {
        const FswOutputs o = run_frame(pcf, Frame{k, true, true});
        EXPECT_FALSE(o.display.pitch_valid);   // still removed after recovery of samples
        EXPECT_TRUE(o.display.pitch_fail);
    }
    pcf.reset();
    EXPECT_FALSE(pcf.state().theta_latch);
}

// Verifies: LLR-022
TEST(Pcf, TC_043_Normal_same_frame_reaction_to_confirmed_fault) {
    Pcf pcf;
    run_frame(pcf, Frame{1U, true, true});
    run_frame(pcf, Frame{2U, false, true});            // first rejected attitude frame
    const FswOutputs o = run_frame(pcf, Frame{3U, false, true});  // confirmation frame
    EXPECT_EQ(o.display.mode, Mode::Fallback);              // display already shows Fallback
    EXPECT_EQ(o.de_cmd, cfg::kDeTrim);                  // command already the Fallback law
    EXPECT_EQ(o.display.fault_source, FaultSource::PitchAttitude);
}

// Verifies: LLR-022
TEST(Pcf, TC_044_Robustness_de_cmd_prev_equals_previous_output_and_q_fault_degrades) {
    Pcf pcf;
    const FswInputs in1{0.15, {cfg::kThetaTrim, true, 1U}, {0.0, true, 1U}, cfg::kDeTrim};
    const FswOutputs o1 = pcf.step(in1);
    EXPECT_EQ(pcf.state().de_cmd_prev, o1.de_cmd);
    // two rejected pitch-rate frames (NaN, then stale counter) -> Degraded, Degraded law in same frame
    const FswInputs in2{0.15, {cfg::kThetaTrim, true, 2U}, {std::numeric_limits<double>::quiet_NaN(), true, 2U}, o1.de_cmd};
    const FswOutputs o2 = pcf.step(in2);
    EXPECT_EQ(o2.display.mode, Mode::Normal);
    const FswInputs in3{0.15, {cfg::kThetaTrim, true, 3U}, {0.0, true, 2U}, o2.de_cmd};
    const FswOutputs o3 = pcf.step(in3);
    EXPECT_EQ(o3.display.mode, Mode::Degraded);
    EXPECT_EQ(o3.display.fault_source, FaultSource::PitchRate);
    const double expected = cfg::kDeTrim - cfg::kKpDegraded * (0.15 - cfg::kThetaTrim);
    EXPECT_NEAR(o3.de_cmd, expected < cfg::kDeTrim - cfg::kDegradedLimit ? cfg::kDeTrim - cfg::kDegradedLimit : expected, 1e-12);
}

// Verifies: LLR-023
TEST(Pcf, TC_045_Normal_reset_initial_state) {
    Pcf pcf;
    const PcfState& s = pcf.state();
    EXPECT_EQ(s.mode, Mode::Normal);
    EXPECT_EQ(s.source, FaultSource::None);
    EXPECT_EQ(s.integral, 0.0);
    EXPECT_EQ(s.q_count.count, 0U);
    EXPECT_EQ(s.theta_count.count, 0U);
    EXPECT_EQ(s.elevator_count.count, 0U);
    EXPECT_FALSE(s.q_fresh.has_seq);
    EXPECT_FALSE(s.theta_fresh.has_seq);
    EXPECT_EQ(s.q_held, 0.0);
    EXPECT_EQ(s.theta_held, cfg::kThetaTrim);
    EXPECT_EQ(s.ref_held, cfg::kThetaTrim);
    EXPECT_EQ(s.de_cmd_prev, cfg::kDeTrim);
    EXPECT_EQ(s.de_expected, cfg::kDeTrim);
    EXPECT_FALSE(s.theta_latch);
}

// Verifies: LLR-023
TEST(Pcf, TC_046_Robustness_reset_after_faults_restores_everything) {
    Pcf pcf;
    for (std::uint32_t k = 1U; k < 10U; ++k) {
        const FswInputs in{0.3, {0.2, k > 3U, k}, {0.5, false, k}, 0.7};
        pcf.step(in);
    }
    ASSERT_EQ(pcf.state().mode, Mode::Fallback);
    pcf.reset();
    const PcfState& s = pcf.state();
    EXPECT_EQ(s.mode, Mode::Normal);
    EXPECT_EQ(s.source, FaultSource::None);
    EXPECT_EQ(s.integral, 0.0);
    EXPECT_EQ(s.q_count.count, 0U);
    EXPECT_EQ(s.theta_count.count, 0U);
    EXPECT_EQ(s.elevator_count.count, 0U);
    EXPECT_FALSE(s.q_fresh.has_seq);
    EXPECT_FALSE(s.theta_fresh.has_seq);
    EXPECT_EQ(s.q_held, 0.0);
    EXPECT_EQ(s.theta_held, cfg::kThetaTrim);
    EXPECT_EQ(s.ref_held, cfg::kThetaTrim);
    EXPECT_EQ(s.de_cmd_prev, cfg::kDeTrim);
    EXPECT_EQ(s.de_expected, cfg::kDeTrim);
    EXPECT_FALSE(s.theta_latch);
}

// Verifies: LLR-004, LLR-005, LLR-006
TEST(Pcf, TC_050_Robustness_counter_skip_rides_through_out_of_order_confirms) {
    Pcf pcf;
    for (std::uint32_t k = 1U; k <= 3U; ++k) {
        run_frame(pcf, Frame{k, true, true});
    }
    // One skipped sample: a single rejected frame, so no mode change (2-frame rule).
    EXPECT_EQ(run_frame(pcf, Frame{5U, true, true}).display.mode, Mode::Normal);
    for (std::uint32_t k = 6U; k <= 12U; ++k) {
        EXPECT_EQ(run_frame(pcf, Frame{k, true, true}).display.mode, Mode::Normal);
    }
    // An old sample delivered out of order rejects two frames (4, then 13 != 4 + 1),
    // so the fault is confirmed; attitude has priority, giving Fallback (CR-005).
    EXPECT_EQ(run_frame(pcf, Frame{4U, true, true}).display.mode, Mode::Normal);
    const FswOutputs o = run_frame(pcf, Frame{13U, true, true});
    EXPECT_EQ(o.display.mode, Mode::Fallback);
    EXPECT_EQ(o.display.fault_source, FaultSource::PitchAttitude);
}

// Verifies: LLR-022, LLR-025
TEST(Pcf, TC_053_Robustness_command_ramps_after_large_error_and_into_fallback) {
    Pcf pcf;
    double prev = cfg::kDeTrim;
    std::uint32_t k = 1U;
    for (; k <= 20U; ++k) {                                       // large error: law far from trim
        const FswInputs in{0.3, {cfg::kThetaTrim, true, k}, {0.0, true, k}, pcf.state().de_cmd_prev};
        const FswOutputs o = pcf.step(in);
        EXPECT_LE(std::fabs(o.de_cmd - prev), cfg::kCmdRateStep + 1e-15);
        prev = o.de_cmd;
    }
    ASSERT_GT(std::fabs(prev - cfg::kDeTrim), 5.0 * cfg::kCmdRateStep);  // moved well away from trim
    bool reached_trim = false;
    for (; k <= 60U; ++k) {                                       // attitude invalid: Fallback
        const FswInputs in{0.3, {cfg::kThetaTrim, false, k}, {0.0, true, k}, pcf.state().de_cmd_prev};
        const FswOutputs o = pcf.step(in);
        EXPECT_LE(std::fabs(o.de_cmd - prev), cfg::kCmdRateStep + 1e-15);
        if (reached_trim) {
            EXPECT_EQ(o.de_cmd, cfg::kDeTrim);                    // holds trim exactly once reached
        }
        reached_trim = reached_trim || (o.de_cmd == cfg::kDeTrim);
        prev = o.de_cmd;
    }
    EXPECT_EQ(pcf.state().mode, Mode::Fallback);
    EXPECT_TRUE(reached_trim);
}

