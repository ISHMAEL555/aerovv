#include "fault_injector.hpp"

#include "actuator.hpp"

namespace aerovv::sim {

FaultInjector::FaultInjector(const FaultConfig& cfg)
    : cfg_(cfg), captured_(false), q_frozen_{0.0, true, 0U} {}

bool FaultInjector::active(double t) const {
    // Half a microsecond of slack so a start time on a frame boundary is not missed
    // through floating-point rounding of t = k * 0.01.
    return cfg_.type != FaultType::None && t >= cfg_.t_start - 5e-7 && t < cfg_.t_end - 5e-7;
}

void FaultInjector::apply(double t, SensorReading& q, SensorReading& theta) {
    if (!active(t)) {
        return;
    }
    switch (cfg_.type) {
        case FaultType::QDropout:
            q = SensorReading{0.0, false, q.seq};
            break;
        case FaultType::QStale:
            if (!captured_) {
                q_frozen_ = q;
                captured_ = true;
            }
            q = q_frozen_;
            break;
        case FaultType::QValue:
            q.value = cfg_.value;
            break;
        case FaultType::ThetaInvalid:
            theta = SensorReading{0.0, false, theta.seq};
            break;
        case FaultType::ThetaDrift:
            theta.value += cfg_.value * (t - cfg_.t_start);
            break;
        case FaultType::QBias:
            q.value += cfg_.value;
            break;
        case FaultType::QScale:
            q.value *= cfg_.value;
            break;
        case FaultType::QStuckLive:
            if (!captured_) {
                q_frozen_ = q;
                captured_ = true;
            }
            q.value = q_frozen_.value;  // counter and flag stay live
            break;
        case FaultType::ThetaBias:
            theta.value += cfg_.value;
            break;
        case FaultType::ElevatorStuck:
        case FaultType::ElevatorJamAt:
        case FaultType::ElevatorRunaway:
        case FaultType::ElevatorFeedbackBias:
        case FaultType::None:
            break;
    }
}

bool FaultInjector::elevator_stuck(double t) const {
    return cfg_.type == FaultType::ElevatorStuck && active(t);
}

double FaultInjector::actuator_target(double t, double de_cmd) const {
    if (!active(t)) {
        return de_cmd;
    }
    if (cfg_.type == FaultType::ElevatorJamAt) {
        return cfg_.value;
    }
    if (cfg_.type == FaultType::ElevatorRunaway) {
        return (cfg_.value >= 0.0) ? kElevatorStop : -kElevatorStop;
    }
    return de_cmd;
}

double FaultInjector::reported_position(double t, double de_true) const {
    if (cfg_.type == FaultType::ElevatorFeedbackBias && active(t)) {
        return de_true + cfg_.value;
    }
    return de_true;
}

}  // namespace aerovv::sim
