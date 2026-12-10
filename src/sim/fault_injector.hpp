// Fault injector (test equipment). Implements the CLAUDE.md fault scenarios by
// corrupting sensor readings or freezing the actuator from a start time onward.
//
//   F1 QDropout      pitch-rate validity flag false (value reported as 0)
//   F2 QStale        pitch-rate value and sequence counter frozen at onset
//   F3 QValue        pitch-rate value replaced by `value` (out of range, NaN, inf)
//   F4 ThetaInvalid  pitch-attitude validity flag false (value reported as 0)
//   F5 ElevatorStuck actuator frozen at its position at onset
//   F7 ThetaDrift    pitch attitude reads theta + value * (t - t_start); value in rad/s
//   (F6 is a large reference step, not a fault; it is set in the scenario.)
#pragma once

#include "sensors.hpp"

namespace aerovv::sim {

enum class FaultType { None, QDropout, QStale, QValue, ThetaInvalid, ElevatorStuck, ThetaDrift };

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

private:
    bool active(double t) const;

    FaultConfig cfg_;
    bool captured_;
    SensorReading q_frozen_;
};

}  // namespace aerovv::sim
