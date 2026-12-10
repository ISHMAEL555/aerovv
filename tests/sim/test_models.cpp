// Model validation tests for the simulation (test equipment), Phase 3.
//
// These are NOT requirement-based tests of the flight software. They validate that
// the test equipment matches the hand calculation in CONOPS §5–6, so closed-loop
// results can be trusted. Names: MV_<nnn>_<name>; tag: "Validates:".
//
// Match tolerance (TBD-sp-match-tolerance = 0.5 %, docs/tbd_register.md):
//   expected error sources: RK4 at 1 ms ~1e-8; linear interpolation of crossings
//   at 1 ms ~1e-4; nonlinearity with a 0.001 rad perturbation ~1e-4.
//   0.5 % gives >10x margin on these and still detects a dropped C_Lq term
//   (which shifts omega_n by ~1 %).

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <cstdio>
#include <vector>

#include "actuator.hpp"
#include "dynamics.hpp"
#include "fault_injector.hpp"
#include "plant.hpp"
#include "sensors.hpp"

using namespace aerovv::sim;

namespace {

constexpr double kTol = 0.005;  // 0.5 % relative (TBD-sp-match-tolerance)

// Hand-calculated values, CONOPS §5.2 and §6.4.
constexpr double kAlphaTrimHand = 0.053441;
constexpr double kDeTrimHand = -0.13427;
constexpr double kOmegaDHand = 9.703;      // rad/s
constexpr double kZetaHand = 0.4363;
constexpr double kAlphaGainHand = -0.2974; // rad/rad
constexpr double kQGainHand = -1.2059;     // (rad/s)/rad

SimState trim_state() {
    const Trim t = compute_trim();
    return SimState{PlantState{t.alpha, 0.0, t.alpha}, t.de};
}

double rel_err(double measured, double expected) {
    return std::fabs(measured - expected) / std::fabs(expected);
}

}  // namespace

// Validates: CONOPS-5.2 (trim)
TEST(Model, MV_001_trim_matches_hand_calculation) {
    const Trim t = compute_trim();
    std::printf("[MV_001] alpha_trim = %.7f rad (hand %.6f), de_trim = %.7f rad (hand %.5f)\n",
                t.alpha, kAlphaTrimHand, t.de, kDeTrimHand);
    EXPECT_NEAR(t.alpha, kAlphaTrimHand, 5e-6);
    EXPECT_NEAR(t.de, kDeTrimHand, 5e-6);
    const PlantState d = plant_derivative(trim_state().plant, t.de);
    EXPECT_NEAR(d.alpha, 0.0, 1e-8);
    EXPECT_NEAR(d.q, 0.0, 1e-8);
}

// Validates: CONOPS-6.4 (short-period omega_d and zeta, free response)
TEST(Model, MV_002_short_period_free_response) {
    SimState s = trim_state();
    const double alpha_trim = s.plant.alpha;
    const double de_trim = s.de;
    s.plant.alpha += 0.001;
    std::vector<double> x;
    for (int i = 0; i < 3000; ++i) {
        x.push_back(s.plant.alpha - alpha_trim);
        integrate(s, de_trim, true, kSubstep, kActuatorTau);
    }
    std::vector<double> crossings;  // times of zero crossings
    std::vector<double> extrema;    // |x| at extrema (parabolic interpolation)
    for (std::size_t i = 1; i + 1 < x.size(); ++i) {
        if ((x[i] > 0.0) != (x[i + 1] > 0.0)) {
            crossings.push_back(kSubstep * (static_cast<double>(i) + x[i] / (x[i] - x[i + 1])));
        }
        if (std::fabs(x[i]) > std::fabs(x[i - 1]) && std::fabs(x[i]) >= std::fabs(x[i + 1])) {
            const double a = x[i - 1], b = x[i], c = x[i + 1];
            const double p = 0.5 * (a - c) / (a - 2.0 * b + c);
            extrema.push_back(std::fabs(b - 0.25 * (a - c) * p));
        }
    }
    ASSERT_GE(crossings.size(), 3U);
    ASSERT_GE(extrema.size(), 3U);
    const double half_period = (crossings[2] - crossings[0]) / 2.0;
    const double omega_d = 3.14159265358979323846 / half_period;
    const double delta = std::log(extrema[1] / extrema[2]);  // per half period
    const double zeta = delta / std::sqrt(3.14159265358979323846 * 3.14159265358979323846 + delta * delta);
    std::printf("[MV_002] omega_d = %.5f rad/s (hand %.3f, err %.4f %%), zeta = %.5f (hand %.4f, err %.4f %%)\n",
                omega_d, kOmegaDHand, 100.0 * rel_err(omega_d, kOmegaDHand), zeta, kZetaHand,
                100.0 * rel_err(zeta, kZetaHand));
    EXPECT_LT(rel_err(omega_d, kOmegaDHand), kTol);
    EXPECT_LT(rel_err(zeta, kZetaHand), kTol);
}

// Validates: CONOPS-6.4 (steady-state response to an elevator step)
TEST(Model, MV_003_elevator_step_steady_state) {
    SimState s = trim_state();
    const double alpha_trim = s.plant.alpha;
    const double step = 0.001;
    s.de += step;
    // Measured at t = 2 s. The short-period transient has then decayed to
    // e^(-4.705 * 2) ~ 1e-4 of its size. Holding longer is wrong: with q != 0 the
    // flight path angle drifts and the gravity term m g cos(gamma), whose slope is zero
    // in the linearisation, adds an error that grows with step * t^2 (measured 0.67 %
    // at 6 s, 0.065 % at 2 s; Phase 3 log, first-run failure of this test).
    integrate(s, s.de, true, 2.0, kActuatorTau);
    const double a_gain = (s.plant.alpha - alpha_trim) / step;
    const double q_gain = s.plant.q / step;
    std::printf("[MV_003] dalpha/dde = %.5f (hand %.4f, err %.4f %%), dq/dde = %.5f (hand %.4f, err %.4f %%)\n",
                a_gain, kAlphaGainHand, 100.0 * rel_err(a_gain, kAlphaGainHand), q_gain, kQGainHand,
                100.0 * rel_err(q_gain, kQGainHand));
    EXPECT_LT(rel_err(a_gain, kAlphaGainHand), kTol);
    EXPECT_LT(rel_err(q_gain, kQGainHand), kTol);
}

// Validates: TBD-register actuator allocation (first-order lag, stops, stuck)
TEST(Model, MV_004_actuator_lag_stops_and_stuck) {
    SimState s = trim_state();
    s.de = 0.0;
    integrate(s, 0.1, false, kActuatorTau - std::fmod(kActuatorTau, kSubstep), kActuatorTau);
    // after ~tau (rounded down to the 1 ms grid) the lag reaches ~63 % of the step
    const double t = kActuatorTau - std::fmod(kActuatorTau, kSubstep);
    EXPECT_NEAR(s.de, 0.1 * (1.0 - std::exp(-t / kActuatorTau)), 1e-6);
    integrate(s, 10.0, false, 1.0, kActuatorTau);
    EXPECT_DOUBLE_EQ(s.de, kElevatorStop);
    const double held = s.de;
    integrate(s, -10.0, true, 0.5, kActuatorTau);
    EXPECT_DOUBLE_EQ(s.de, held);
}

// Validates: TBD-register gyro range check (max |q| < 250 deg/s under full elevator)
TEST(Model, MV_005_gyro_range_covers_full_elevator) {
    double q_max = 0.0;
    for (const double stop : {kElevatorStop, -kElevatorStop}) {
        SimState s = trim_state();
        s.de = stop;
        for (int i = 0; i < 5000; ++i) {
            integrate(s, stop, true, kSubstep, kActuatorTau);
            q_max = std::fmax(q_max, std::fabs(s.plant.q));
        }
    }
    std::printf("[MV_005] max |q| = %.4f rad/s (%.1f deg/s) vs full scale 4.3633 rad/s (250 deg/s)\n",
                q_max, q_max * 180.0 / 3.14159265358979323846);
    EXPECT_LT(q_max, 4.3633);
}

// Validates: sensor model (noise sigma, sequence counter)
TEST(Model, MV_006_sensor_noise_and_sequence) {
    Gyro g(42U);
    const int n = 100000;
    double sum = 0.0, sum2 = 0.0;
    std::uint32_t last = 0U;
    for (int i = 0; i < n; ++i) {
        const SensorReading r = g.sample(0.0);
        sum += r.value;
        sum2 += r.value * r.value;
        EXPECT_EQ(r.seq, last + 1U);
        last = r.seq;
    }
    const double sd = std::sqrt(sum2 / n - (sum / n) * (sum / n));
    // standard error of the sample s.d. ~ sigma/sqrt(2n) = 0.22 %; 1 % is ~4.5 s.e.
    EXPECT_LT(rel_err(sd, kGyroSigma), 0.01);
    AttitudeSensor a;
    EXPECT_EQ(a.sample(0.3).value, 0.3);
    EXPECT_EQ(a.sample(0.3).seq, 2U);
}

// Validates: fault injector behaviours F1-F5, F7
TEST(Model, MV_007_fault_injector) {
    SensorReading q{0.1, true, 7U}, th{0.05, true, 7U};
    FaultInjector none({FaultType::QDropout, 1.0, 0.0, std::numeric_limits<double>::infinity()});
    none.apply(0.99, q, th);
    EXPECT_TRUE(q.valid);  // before onset: untouched
    none.apply(1.0, q, th);
    EXPECT_FALSE(q.valid);  // F1

    FaultInjector stale({FaultType::QStale, 0.0, 0.0, std::numeric_limits<double>::infinity()});
    SensorReading q1{0.2, true, 1U}, q2{0.3, true, 2U};
    stale.apply(0.0, q1, th);
    stale.apply(0.01, q2, th);
    EXPECT_EQ(q2.value, 0.2);  // F2: value frozen
    EXPECT_EQ(q2.seq, 1U);     // F2: counter frozen

    FaultInjector bad({FaultType::QValue, 0.0, std::nan(""), std::numeric_limits<double>::infinity()});
    SensorReading q3{0.2, true, 3U};
    bad.apply(0.0, q3, th);
    EXPECT_TRUE(std::isnan(q3.value));  // F3
    EXPECT_TRUE(q3.valid);

    FaultInjector tinv({FaultType::ThetaInvalid, 0.0, 0.0, std::numeric_limits<double>::infinity()});
    SensorReading th2{0.05, true, 9U};
    tinv.apply(0.0, q3, th2);
    EXPECT_FALSE(th2.valid);  // F4

    FaultInjector stuck({FaultType::ElevatorStuck, 2.0, 0.0, std::numeric_limits<double>::infinity()});
    EXPECT_FALSE(stuck.elevator_stuck(1.99));
    EXPECT_TRUE(stuck.elevator_stuck(2.0));  // F5

    FaultInjector clears({FaultType::QDropout, 1.0, 0.0, 2.0});
    SensorReading qc{0.1, true, 1U};
    clears.apply(2.0, qc, th);
    EXPECT_TRUE(qc.valid);  // t_end: fault cleared (latching scenarios)

    FaultInjector drift({FaultType::ThetaDrift, 1.0, 0.002, std::numeric_limits<double>::infinity()});
    SensorReading th3{0.05, true, 1U};
    drift.apply(3.0, q3, th3);
    EXPECT_NEAR(th3.value, 0.05 + 0.004, 1e-12);  // F7
}
