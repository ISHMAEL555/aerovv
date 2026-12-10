// Combined plant + actuator integration (test equipment).
#pragma once

#include "actuator.hpp"
#include "plant.hpp"

namespace aerovv::sim {

struct SimState {
    PlantState plant;
    double de;  // actual elevator position, rad
};

// Integration sub-step. RK4 at 1 ms: (omega_n h)^4 ~ 1e-8, far below every
// tolerance used (see tests/sim, MV_001).
constexpr double kSubstep = 0.001;  // s

// Advance the state by duration dt (a multiple of kSubstep) with the elevator
// command held constant (zero-order hold from the flight software). tau and rate_max
// are the actuator time constant and slew-rate limit (actuator.hpp).
void integrate(SimState& s, double de_cmd, bool stuck, double dt, double tau,
               double rate_max = kActuatorRateMin);

}  // namespace aerovv::sim
