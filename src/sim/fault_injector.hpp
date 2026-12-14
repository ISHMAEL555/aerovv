// Fault injector (test equipment). Implements the docs/plans/standards.md fault scenarios by
// corrupting sensor readings or freezing the actuator from a start time onward.
//
//   F1 QDropout      pitch-rate validity flag false (value reported as 0)
//   F2 QStale        pitch-rate value and sequence counter frozen at onset
//   F3 QValue        pitch-rate value replaced by `value` (out of range, NaN, inf)
//   F4 ThetaInvalid  pitch-attitude validity flag false (value reported as 0)
//   F5 ElevatorStuck actuator frozen at its position at onset
//   F7 ThetaDrift    pitch attitude reads theta + value * (t - t_start); value in rad/s
//   (F6 is a large reference step, not a fault; it is set in the scenario.)
// Added by CR-007 (actuator fault classes, ER1-19):
//   ElevatorJamAt          actuator ignores the command, drives to position `value` (rad)
//                          and stays there: a jam at an arbitrary position
//   ElevatorRunaway        actuator ignores the command and drives to the stop on the
//                          side of sign(`value`)
//   ElevatorFeedbackBias   reported elevator position = true position + `value` (rad);
//                          the actuator itself is healthy
// Added for ER1-20 / ER1-09 (sensor errors the PCF cannot detect):
//   QBias        pitch rate reads q + `value` (rad/s)
//   QScale       pitch rate reads q * `value` (e.g. -1: polarity reversed)
//   QStuckLive   pitch-rate value frozen at onset; sequence counter keeps counting
//   ThetaBias    pitch attitude reads theta + `value` (rad)
#pragma once

#include "sensors.hpp"

namespace aerovv::sim {

enum class FaultType {
    None, QDropout, QStale, QValue, ThetaInvalid, ElevatorStuck, ThetaDrift,
    ElevatorJamAt, ElevatorRunaway, ElevatorFeedbackBias,
    QBias, QScale, QStuckLive, ThetaBias
};

struct FaultConfig {
    FaultType type;
    double t_start;  // s
    double value;    // meaning depends on type (see above)
    double t_end;    // s, fault clears at t_end (infinity = permanent); used for latching tests
};

class FaultInjector {
public:
    explicit FaultInjector(const FaultConfig& cfg);

    // Corrupt this frame's readings in place according to the fault.
    void apply(double t, SensorReading& q, SensorReading& theta);

    // True when the actuator is frozen at time t.
    bool elevator_stuck(double t) const;

    // Position the actuator drives towards at time t: the FSW command, unless a jam-at or
    // runaway fault replaces it.
    double actuator_target(double t, double de_cmd) const;

    // Elevator position reported to the FSW at time t (true position, plus any bias).
    double reported_position(double t, double de_true) const;

private:
    bool active(double t) const;

    FaultConfig cfg_;
    bool captured_;
    SensorReading q_frozen_;
};

}  // namespace aerovv::sim
