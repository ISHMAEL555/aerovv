// Closed-loop simulation executable (test equipment).
//
// Usage: aerovv_sim <scenario.json> <out.csv>
//
// Scenario JSON:
//   {
//     "name": "F1_q_dropout",
//     "duration": 20.0,                          // s
//     "seed": 1,                                 // gyro noise seed
//     "actuator_tau": 0.016352,                  // optional, s (allocation range, actuator.hpp)
//     "actuator_rate": 6.159986,                 // optional, rad/s slew limit (>= allocation, CR-006)
//     "sensor_delay_frames": 1,                  // optional, both sensors delivered N frames late (ER1-09)
//     "reference": [{"t": 2.0, "offset": 0.08727}],  // theta_ref = theta_trim + offset (rad) from t
//     "fault": {"type": "q_dropout", "t_start": 5.0, "value": 0.0, "t_end": 6.0}  // optional; t_end optional
//     "faults": [{...}, {...}]                   // optional, several faults (CR-007); same fields
//   }
// Fault types: q_dropout, q_stale, q_value, theta_invalid, elevator_stuck, theta_drift,
// elevator_jam_at, elevator_runaway, elevator_feedback_bias (CR-007),
// q_bias, q_scale, q_stuck_live, theta_bias (ER1-20 / ER1-09).
// "value" and reference "offset" may be a number or "nan", "inf", "-inf".
//
// Each 0.01 s frame: sample sensors -> inject faults -> PCF step -> log -> integrate plant.

#include <cmath>
#include <cstdio>
#include <fstream>
#include <deque>
#include <limits>
#include <utility>
#include <stdexcept>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "config.hpp"
#include "actuator.hpp"
#include "dynamics.hpp"
#include "fault_injector.hpp"
#include "pcf.hpp"
#include "sensors.hpp"

using aerovv::fsw::FswInputs;
using aerovv::fsw::FswOutputs;
using aerovv::fsw::Pcf;
using aerovv::fsw::SensorSample;
using namespace aerovv::sim;

namespace {

struct RefStep {
    double t;
    double offset;
};

double parse_value(const nlohmann::json& v) {
    if (v.is_string()) {
        const std::string s = v.get<std::string>();
        if (s == "nan") return std::numeric_limits<double>::quiet_NaN();
        if (s == "inf") return std::numeric_limits<double>::infinity();
        if (s == "-inf") return -std::numeric_limits<double>::infinity();
        throw std::runtime_error("bad fault value: " + s);
    }
    return v.get<double>();
}

FaultConfig parse_one_fault(const nlohmann::json& f) {
    constexpr double kNever = std::numeric_limits<double>::infinity();
    const std::string type = f["type"].get<std::string>();
    FaultType t = FaultType::None;
    if (type == "q_dropout") t = FaultType::QDropout;
    else if (type == "q_stale") t = FaultType::QStale;
    else if (type == "q_value") t = FaultType::QValue;
    else if (type == "theta_invalid") t = FaultType::ThetaInvalid;
    else if (type == "elevator_stuck") t = FaultType::ElevatorStuck;
    else if (type == "theta_drift") t = FaultType::ThetaDrift;
    else if (type == "elevator_jam_at") t = FaultType::ElevatorJamAt;
    else if (type == "elevator_runaway") t = FaultType::ElevatorRunaway;
    else if (type == "elevator_feedback_bias") t = FaultType::ElevatorFeedbackBias;
    else if (type == "q_bias") t = FaultType::QBias;
    else if (type == "q_scale") t = FaultType::QScale;
    else if (type == "q_stuck_live") t = FaultType::QStuckLive;
    else if (type == "theta_bias") t = FaultType::ThetaBias;
    else throw std::runtime_error("unknown fault type: " + type);
    return FaultConfig{t, f["t_start"].get<double>(), f.contains("value") ? parse_value(f["value"]) : 0.0,
                       f.contains("t_end") ? f["t_end"].get<double>() : kNever};
}

// All faults of a scenario: "fault" (one) and/or "faults" (a list).
std::vector<FaultInjector> parse_faults(const nlohmann::json& j) {
    std::vector<FaultInjector> out;
    if (j.contains("fault")) out.emplace_back(parse_one_fault(j["fault"]));
    if (j.contains("faults")) {
        for (const auto& f : j["faults"]) out.emplace_back(parse_one_fault(f));
    }
    return out;
}

double reference_at(double t, double theta_trim, const std::vector<RefStep>& steps) {
    double offset = 0.0;
    for (const RefStep& s : steps) {
        if (t >= s.t - 5e-7) offset = s.offset;
    }
    return theta_trim + offset;
}

SensorSample to_fsw(const SensorReading& r) {
    return SensorSample{r.value, r.valid, r.seq};
}

void write_row(std::ofstream& out, double t, double ref, const SimState& s, const FswInputs& in,
               const FswOutputs& o) {
    char buf[512];
    std::snprintf(buf, sizeof(buf),
                  "%.2f,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%u,%.9g,%d,%d,%d,%d,%.9g,%d\n", t, ref,
                  s.plant.alpha, s.plant.q, s.plant.theta, o.de_cmd, s.de, in.q.value,
                  in.q.valid ? 1 : 0, in.q.seq, in.theta.value, in.theta.valid ? 1 : 0,
                  static_cast<int>(o.display.mode), static_cast<int>(o.display.fault_source),
                  o.display.pitch_valid ? 1 : 0, o.display.pitch, o.display.pitch_fail ? 1 : 0);
    out << buf;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: %s <scenario.json> <out.csv>\n", argv[0]);
        return 2;
    }
    std::ifstream in_file(argv[1]);
    const nlohmann::json j = nlohmann::json::parse(in_file);
    const double duration = j["duration"].get<double>();
    std::vector<RefStep> steps;
    if (j.contains("reference")) {
        for (const auto& r : j["reference"]) steps.push_back({r["t"].get<double>(), parse_value(r["offset"])});
    }
    std::vector<FaultInjector> faults = parse_faults(j);
    Gyro gyro(j.value("seed", 1U));
    AttitudeSensor attitude;
    Pcf pcf;
    const double tau = j.value("actuator_tau", kActuatorTau);
    const double rate_max = j.value("actuator_rate", kActuatorRateMin);
    const unsigned delay = j.value("sensor_delay_frames", 0U);
    std::deque<std::pair<SensorReading, SensorReading>> pipe;  // (q, theta) in transit

    const Trim trim = compute_trim();
    SimState s{PlantState{trim.alpha, 0.0, trim.alpha}, trim.de};
    for (unsigned i = 0; i < delay; ++i) {  // sensors already running at trim before t = 0
        pipe.emplace_back(gyro.sample(s.plant.q), attitude.sample(s.plant.theta));
    }
    std::ofstream out(argv[2]);
    out << "t,theta_ref,alpha,q,theta,de_cmd,de_pos,q_meas,q_valid,q_seq,theta_meas,theta_valid,"
           "mode,fault_source,disp_pitch_valid,disp_pitch,disp_pitch_fail\n";

    const long frames = std::lround(duration / aerovv::fsw::cfg::kFramePeriod);
    for (long k = 0; k <= frames; ++k) {
        const double t = static_cast<double>(k) * aerovv::fsw::cfg::kFramePeriod;
        SensorReading q = gyro.sample(s.plant.q);
        SensorReading theta = attitude.sample(s.plant.theta);
        double de_reported = s.de;
        bool stuck = false;
        for (FaultInjector& f : faults) {
            f.apply(t, q, theta);
            de_reported = f.reported_position(t, de_reported);
            stuck = stuck || f.elevator_stuck(t);
        }
        pipe.emplace_back(q, theta);  // transport delay: deliver the sample taken `delay` frames ago
        q = pipe.front().first;
        theta = pipe.front().second;
        pipe.pop_front();
        const double ref = reference_at(t, trim.alpha, steps);
        const FswInputs in{ref, to_fsw(theta), to_fsw(q), de_reported};
        const FswOutputs o = pcf.step(in);
        write_row(out, t, ref, s, in, o);
        double target = o.de_cmd;
        for (const FaultInjector& f : faults) target = f.actuator_target(t, target);
        integrate(s, target, stuck, aerovv::fsw::cfg::kFramePeriod, tau, rate_max);
    }
    return 0;
}
