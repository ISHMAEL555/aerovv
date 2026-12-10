// Elevator actuator model (test equipment): first-order lag with position stops.
//
// Time constant: the actuator is an item outside the boundary. The PCF design
// allocates it a requirement: phase lag at the short-period frequency
// omega_n = 10.783 rad/s of at most 10 deg, so tau <= tan(10 deg) / omega_n
// = 0.016352 s (docs/tbd_register.md, TBD-actuator-bandwidth). The sim uses this
// worst case allowed by the allocation.
// Stops: +-45 deg, the source autopilot's elevator limit (TBD register).
#pragma once

namespace aerovv::sim {

constexpr double kActuatorTau = 0.016352;   // s, worst case allowed by the allocation
constexpr double kElevatorStop = 0.7853982; // rad (45 deg)

// d(de)/dt for a first-order lag towards the command; zero when stuck.
double actuator_rate(double de_pos, double de_cmd, bool stuck);

// Physical stops: clamp a position to +-kElevatorStop.
double apply_stops(double de_pos);

}  // namespace aerovv::sim
