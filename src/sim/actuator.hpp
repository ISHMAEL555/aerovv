// Elevator actuator model (test equipment): first-order lag with position stops.
//
// Time constant: the actuator is an item outside the boundary. The PCF design
// allocates it a requirement (docs/tbd_register.md, TBD-actuator-bandwidth):
//   upper bound: phase lag at omega_n = 10.783 rad/s of at most 10 deg,
//                tau <= tan(10 deg) / omega_n = 0.016352 s;
//   lower bound (added by CR-003): tau >= 0.008176 s (half the upper bound), so the
//                flight software's expected-position model has a bounded error.
// The sim uses the upper bound by default; scenarios may set any tau in the range.
// Slew rate (added by CR-006): the actuator is allocated a slew rate of at least
//   R_act = (pi/3) / 0.17 s = 6.16 rad/s, the slowest rated speed of the reference
//   servo (Hitec HS-5087MH, 0.17 s/60 deg; TBD register §2.4). The sim uses this lower
//   bound by default; scenarios may set a faster rate.
// Stops: +-45 deg, the source autopilot's elevator limit (TBD register).
#pragma once

namespace aerovv::sim {

constexpr double kActuatorTau = 0.016352;     // s, upper bound of the allocation (default)
constexpr double kActuatorTauMin = 0.008176;  // s, lower bound of the allocation (CR-003)
constexpr double kElevatorStop = 0.7853982; // rad (45 deg)
constexpr double kActuatorRateMin = 6.159986; // rad/s, (pi/3)/0.17, lower bound of the allocation (CR-006)

// d(de)/dt for a first-order lag (time constant tau) towards the command, limited to
// +-rate_max; zero when stuck.
double actuator_rate(double de_pos, double de_cmd, bool stuck, double tau, double rate_max);

// Physical stops: clamp a position to +-kElevatorStop.
double apply_stops(double de_pos);

}  // namespace aerovv::sim
