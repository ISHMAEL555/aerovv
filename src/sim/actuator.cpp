#include "actuator.hpp"

namespace aerovv::sim {

double actuator_rate(double de_pos, double de_cmd, bool stuck) {
    if (stuck) {
        return 0.0;
    }
    return (de_cmd - de_pos) / kActuatorTau;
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
