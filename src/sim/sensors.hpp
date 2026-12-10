// Sensor models (test equipment).
//
// Sampling: each sensor produces one new sample per 0.01 s frame, taken at the start
// of the frame from the current plant state; transport latency is not modelled
// (TBD-sensor-latency resolved as this assumption, docs/tbd_register.md).
// Each sample carries a validity flag and a sequence counter that increments by one
// per sample (CONOPS IF-02, IF-03).
#pragma once

#include <cstdint>
#include <random>

namespace aerovv::sim {

struct SensorReading {
    double value;
    bool valid;
    std::uint32_t seq;
};

// Gyro white noise: sigma = 0.13 deg/s, mavsim_python/parameters/sensor_parameters.py
// (commit 10363e0). The MPU-6000 datasheet gives 0.05 deg/s-rms (FS_SEL=0, 100 Hz
// filter); the larger source value is used as the conservative choice.
constexpr double kGyroSigma = 0.13 * 3.14159265358979323846 / 180.0;  // rad/s

class Gyro {
public:
    explicit Gyro(std::uint32_t seed);
    SensorReading sample(double q_true);

private:
    std::mt19937 rng_;
    std::normal_distribution<double> noise_;
    std::uint32_t seq_;
};

// Attitude sensor: no sourced noise value exists for this project, so it is modelled
// noise-free (limitation recorded in docs/tbd_register.md, TBD-sensor-noise).
class AttitudeSensor {
public:
    AttitudeSensor();
    SensorReading sample(double theta_true);

private:
    std::uint32_t seq_;
};

}  // namespace aerovv::sim
