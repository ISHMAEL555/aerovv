#include "sensors.hpp"

namespace aerovv::sim {

Gyro::Gyro(std::uint32_t seed) : rng_(seed), noise_(0.0, kGyroSigma), seq_(0U) {}

SensorReading Gyro::sample(double q_true) {
    ++seq_;
    return SensorReading{q_true + noise_(rng_), true, seq_};
}

AttitudeSensor::AttitudeSensor() : seq_(0U) {}

SensorReading AttitudeSensor::sample(double theta_true) {
    ++seq_;
    return SensorReading{theta_true, true, seq_};
}

}  // namespace aerovv::sim
