// Longitudinal short-period plant (test equipment).
//
// States: alpha (rad), q (rad/s), theta (rad). Airspeed is constant (ASM-04).
// Equations: CONOPS §6.2, but with the nonlinear terms kept:
//   - lift uses the source's blended linear/flat-plate model (sigmoid weight);
//   - the gravity term m g cos(gamma) is kept, with gamma = theta - alpha.
// For small perturbations these reduce to the linear model in CONOPS §6.3.
#pragma once

namespace aerovv::sim {

struct PlantState {
    double alpha;  // angle of attack, rad
    double q;      // pitch rate, rad/s
    double theta;  // pitch attitude, rad
};

struct Trim {
    double alpha;  // rad
    double de;     // rad
};

// Stall-blend weight sigma(alpha) from the source aero model.
double stall_blend(double alpha);

// Lift coefficient: blended C_L(alpha) + C_Lq c q / (2V) + C_Lde de.
double lift_coefficient(double alpha, double q, double de);

// Pitching-moment coefficient: C_m0 + C_malpha alpha + C_mq c q / (2V) + C_mde de.
double moment_coefficient(double alpha, double q, double de);

// Time derivative of the plant state for elevator deflection de (rad).
PlantState plant_derivative(const PlantState& x, double de);

// Level-flight trim (gamma = 0, q = 0) from the linear coefficients (CONOPS §5.2).
Trim compute_trim();

}  // namespace aerovv::sim
