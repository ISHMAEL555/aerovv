// Analyses that justify flight-software constants (Phase 4). Names: AN_<nnn>_<name>.
//
// The harness links the UNMODIFIED flight-software functions (validation, controller,
// monitor) with the simulation models. It composes them without the mode manager, so
// that it can measure what happens when a fault is NOT confirmed. Flight code is
// not modified for analysis.
//
//   AN_001  Sensor-fault time budget (TBD register §2.3, decision D4)
//   AN_002  Miscompare threshold and persistence (control design §4)
//   AN_003  Stuck-elevator time budget (upper bound for AN_002)

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>

#include "actuator.hpp"
#include "config.hpp"
#include "controller.hpp"
#include "dynamics.hpp"
#include "fault_injector.hpp"
#include "monitor.hpp"
#include "plant.hpp"
#include "sensors.hpp"
#include "validation.hpp"

namespace fsw = aerovv::fsw;
namespace cfg = aerovv::fsw::cfg;
using namespace aerovv::sim;

namespace {

constexpr double kAlpha0 = 0.47;      // stall-blend angle, source aero model (hazard boundary)
constexpr double kFaultTime = 5.0;    // s, fault and 5 deg reference step together
constexpr double kStep = 0.08727;     // rad, ref-step-max (SYS-001)
constexpr double kHorizon = 60.0;     // s
constexpr double kInf = std::numeric_limits<double>::infinity();

struct RunResult {
    double t_hazard;         // first time |alpha| >= alpha0 after the fault (inf if never)
    double max_healthy_err;  // max |de_pos - de_cmd_prev| (meaningful for healthy actuator)
    double t_detect;         // time the miscompare monitor would confirm (inf if never)
};

// Normal law kept engaged whatever happens (no mode manager): the "unmonitored" PCF.
// tau: actuator time constant within the allocation [kActuatorTauMin, kActuatorTau].
RunResult run_unmonitored(FaultType fault, double step_sign, double duration, double tau = kActuatorTau) {
    Gyro gyro(1U);
    AttitudeSensor att;
    FaultInjector inj({fault, kFaultTime, std::nan(""), std::numeric_limits<double>::infinity()});
    const Trim trim = compute_trim();
    SimState s{PlantState{trim.alpha, 0.0, trim.alpha}, trim.de};
    fsw::FreshnessState qf{0U, false}, tf{0U, false};
    fsw::PersistenceCounter misc{0U};
    double q_held = 0.0, th_held = cfg::kThetaTrim, integral = 0.0, cmd_prev = cfg::kDeTrim;
    double de_exp = cfg::kDeTrim;
    RunResult r{kInf, 0.0, kInf};
    const long frames = std::lround(duration / cfg::kFramePeriod);
    for (long k = 0; k <= frames; ++k) {
        const double t = static_cast<double>(k) * cfg::kFramePeriod;
        SensorReading q = gyro.sample(s.plant.q), th = att.sample(s.plant.theta);
        inj.apply(t, q, th);
        const bool q_ok = fsw::accept_q({q.value, q.valid, q.seq}, qf);
        const bool th_ok = fsw::accept_theta({th.value, th.valid, th.seq}, tf);
        q_held = fsw::hold_value(q_ok, q.value, q_held);
        th_held = fsw::hold_value(th_ok, th.value, th_held);
        const double ref = trim.alpha + ((t >= kFaultTime - 5e-7) ? step_sign * kStep : 0.0);
        de_exp = fsw::expected_position_update(de_exp, cmd_prev);
        r.max_healthy_err = std::fmax(r.max_healthy_err, std::fabs(s.de - de_exp));
        if (fsw::persistence_update(misc, fsw::miscompare_frame(s.de, de_exp), cfg::kMiscompareFrames)
            && r.t_detect == kInf) {
            r.t_detect = t;
        }
        // Same command path as Pcf::step: law, then the command rate limit (CR-006).
        const double cmd = fsw::rate_limit(fsw::compute_command(fsw::Mode::Normal, ref, th_held, q_held, integral),
                                           cmd_prev);
        if (t >= kFaultTime && std::fabs(s.plant.alpha) >= kAlpha0 && r.t_hazard == kInf) {
            r.t_hazard = t - kFaultTime;
        }
        integrate(s, cmd, inj.elevator_stuck(t), cfg::kFramePeriod, tau);
        cmd_prev = cmd;
    }
    return r;
}

}  // namespace

// Analyses: TBD-register-2.3 (N_confirm = 2 within 50 % of time to hazard)
TEST(Analysis, AN_001_sensor_fault_time_budget) {
    const double latency = cfg::kNConfirm * cfg::kFramePeriod;  // detection + same-frame reaction
    for (const auto& [name, f] : {std::pair{"q_dropout", FaultType::QDropout},
                                  std::pair{"q_stale", FaultType::QStale},
                                  std::pair{"q_value_nan", FaultType::QValue},
                                  std::pair{"theta_invalid", FaultType::ThetaInvalid}}) {
        for (const double sign : {1.0, -1.0}) {
            const RunResult r = run_unmonitored(f, sign, kFaultTime + kHorizon);
            std::printf("[AN_001] %-13s step %+0.0f: time to |alpha|>=alpha0 = %s s; budget 50%% = %s s; latency %.2f s\n",
                        name, sign * 5, std::isinf(r.t_hazard) ? ">60" : std::to_string(r.t_hazard).c_str(),
                        std::isinf(r.t_hazard) ? ">30" : std::to_string(0.5 * r.t_hazard).c_str(), latency);
            EXPECT_LE(latency, 0.5 * r.t_hazard);
        }
    }
}

// Largest run of consecutive frames with |position - expected| > threshold for a healthy
// actuator (time constant tau) after a full-range command reversal -45 -> +45 deg, ramped by
// the FSW command rate limit as Pcf::step would (CR-006).
int full_step_frames_over(double tau) {
    SimState s{PlantState{0.0, 0.0, 0.0}, -cfg::kDeMax};
    double de_exp = -cfg::kDeMax, cmd_prev = -cfg::kDeMax;
    int run = 0, worst = 0;
    for (int k = 0; k < 100; ++k) {
        const double cmd = fsw::rate_limit((k == 0) ? -cfg::kDeMax : cfg::kDeMax, cmd_prev);
        de_exp = fsw::expected_position_update(de_exp, cmd_prev);
        run = (std::fabs(s.de - de_exp) > cfg::kMiscompareThreshold) ? run + 1 : 0;
        worst = std::max(worst, run);
        integrate(s, cmd, false, cfg::kFramePeriod, tau);  // actuator only matters here
        cmd_prev = cmd;
    }
    return worst;
}

// Analyses: control-design-4 (miscompare threshold and frames, CR-003)
TEST(Analysis, AN_002_miscompare_constants) {
    // (a) largest healthy |position - expected| in nominal operation (hold, +-5 deg steps),
    //     at both ends of the actuator allocation
    double nominal = 0.0;
    for (const double tau : {kActuatorTauMin, kActuatorTau}) {
        for (const double sign : {0.0, 1.0, -1.0}) {
            nominal = std::fmax(nominal, run_unmonitored(FaultType::None, sign, 30.0, tau).max_healthy_err);
        }
    }
    const double threshold_rule = 2.0 * nominal;
    // (b) full-range command step at both ends of the allocation
    const int over = std::max(full_step_frames_over(kActuatorTauMin), full_step_frames_over(kActuatorTau));
    std::printf("[AN_002] max healthy |pos - expected| (nominal, both tau) = %.6f rad; rule 2x = %.6f rad; configured = %.6f rad\n",
                nominal, threshold_rule, cfg::kMiscompareThreshold);
    std::printf("[AN_002] full-range step: frames above threshold = %d (worst of both tau); configured frames = %u\n",
                over, static_cast<unsigned>(cfg::kMiscompareFrames));
    EXPECT_GE(cfg::kMiscompareThreshold, threshold_rule);
    EXPECT_GT(static_cast<int>(cfg::kMiscompareFrames), over);
}

// Analyses: control-design-4 (stuck-elevator detection within 50 % of time to hazard)
TEST(Analysis, AN_003_stuck_elevator_time_budget) {
    for (const double sign : {1.0, -1.0}) {
        const RunResult r = run_unmonitored(FaultType::ElevatorStuck, sign, kFaultTime + kHorizon);
        const double t_det = r.t_detect - kFaultTime;
        std::printf("[AN_003] stuck elevator, step %+0.0f: detected after %.2f s; time to hazard %s s\n",
                    sign * 5, t_det, std::isinf(r.t_hazard) ? ">60" : std::to_string(r.t_hazard).c_str());
        EXPECT_LT(t_det, kHorizon);              // must be detected at all
        EXPECT_LE(t_det, 0.5 * r.t_hazard);
    }
}
