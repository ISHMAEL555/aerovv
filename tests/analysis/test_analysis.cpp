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
RunResult run_unmonitored(FaultType fault, double step_sign, double duration) {
    Gyro gyro(1U);
    AttitudeSensor att;
    FaultInjector inj({fault, kFaultTime, std::nan(""), std::numeric_limits<double>::infinity()});
    const Trim trim = compute_trim();
    SimState s{PlantState{trim.alpha, 0.0, trim.alpha}, trim.de};
    fsw::FreshnessState qf{0U, false}, tf{0U, false};
    fsw::PersistenceCounter misc{0U};
    double q_held = 0.0, th_held = cfg::kThetaTrim, integral = 0.0, cmd_prev = cfg::kDeTrim;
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
        r.max_healthy_err = std::fmax(r.max_healthy_err, std::fabs(s.de - cmd_prev));
        if (fsw::persistence_update(misc, fsw::miscompare_frame(s.de, cmd_prev), cfg::kMiscompareFrames)
            && r.t_detect == kInf) {
            r.t_detect = t;
        }
        const double cmd = fsw::compute_command(fsw::Mode::Normal, ref, th_held, q_held, integral);
        if (t >= kFaultTime && std::fabs(s.plant.alpha) >= kAlpha0 && r.t_hazard == kInf) {
            r.t_hazard = t - kFaultTime;
        }
        integrate(s, cmd, inj.elevator_stuck(t), cfg::kFramePeriod);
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

// Analyses: control-design-4 (miscompare threshold and frames)
TEST(Analysis, AN_002_miscompare_constants) {
    // (a) largest healthy tracking error in nominal operation: hold, +5 deg and -5 deg steps
    double nominal = 0.0;
    for (const double sign : {0.0, 1.0, -1.0}) {
        nominal = std::fmax(nominal, run_unmonitored(FaultType::None, sign, 30.0).max_healthy_err);
    }
    const double threshold_rule = 2.0 * nominal;
    // (b) full-range command step (-45 -> +45 deg): error after j frames = D * r^j
    const double r = std::exp(-cfg::kFramePeriod / kActuatorTau);
    const double full = 2.0 * cfg::kDeMax;
    int over = 0;  // consecutive frames with error > threshold after the step
    while (full * std::pow(r, over + 1) > cfg::kMiscompareThreshold) ++over;
    std::printf("[AN_002] max healthy error (nominal) = %.6f rad; rule 2x = %.6f rad; configured = %.6f rad\n",
                nominal, threshold_rule, cfg::kMiscompareThreshold);
    std::printf("[AN_002] full-range step: r = %.5f, frames above threshold = %d; configured frames = %u\n",
                r, over, static_cast<unsigned>(cfg::kMiscompareFrames));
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
