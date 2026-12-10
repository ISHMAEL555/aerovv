#include "dynamics.hpp"

#include <cmath>

#include "actuator.hpp"

namespace aerovv::sim {

namespace {

SimState derivative(const SimState& s, double de_cmd, bool stuck, double tau, double rate_max) {
    return SimState{plant_derivative(s.plant, s.de), actuator_rate(s.de, de_cmd, stuck, tau, rate_max)};
}

SimState add_scaled(const SimState& s, const SimState& d, double k) {
    return SimState{
        PlantState{s.plant.alpha + k * d.plant.alpha, s.plant.q + k * d.plant.q,
                   s.plant.theta + k * d.plant.theta},
        s.de + k * d.de};
}

void rk4_step(SimState& s, double de_cmd, bool stuck, double h, double tau, double rate_max) {
    const SimState k1 = derivative(s, de_cmd, stuck, tau, rate_max);
    const SimState k2 = derivative(add_scaled(s, k1, h / 2.0), de_cmd, stuck, tau, rate_max);
    const SimState k3 = derivative(add_scaled(s, k2, h / 2.0), de_cmd, stuck, tau, rate_max);
    const SimState k4 = derivative(add_scaled(s, k3, h), de_cmd, stuck, tau, rate_max);
    SimState sum = add_scaled(k1, k2, 2.0);
    sum = add_scaled(sum, k3, 2.0);
    sum = add_scaled(sum, k4, 1.0);
    s = add_scaled(s, sum, h / 6.0);
    s.de = apply_stops(s.de);
}

}  // namespace

void integrate(SimState& s, double de_cmd, bool stuck, double dt, double tau, double rate_max) {
    const long steps = std::lround(dt / kSubstep);
    for (long i = 0; i < steps; ++i) {
        rk4_step(s, de_cmd, stuck, kSubstep, tau, rate_max);
    }
}

}  // namespace aerovv::sim
