#include "actuator.hpp"

namespace aerovv::sim {

double actuator_rate(double de_pos, double de_cmd, bool stuck, double tau, double rate_max) {
    if (stuck) {
        return 0.0;
    }
    const double rate = (de_cmd - de_pos) / tau;
    if (rate > rate_max) {
        return rate_max;
    }
    if (rate < -rate_max) {
        return -rate_max;
    }
    return rate;
}

double apply_stops(double de_pos) {
    if (de_pos > kElevatorStop) {
        return kElevatorStop;
    }
    if (de_pos < -kElevatorStop) {
        return -kElevatorStop;
    }
    return de_pos;
}

}  // namespace aerovv::sim
