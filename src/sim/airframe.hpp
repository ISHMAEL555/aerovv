// Airframe, atmosphere and flight-condition constants for the simulation (test
// equipment, not flight software).
//
// Aerosonde data: byu-magicc/mavsim_public, commit 10363e0,
// mavsim_python/parameters/aerosonde_parameters.py (CONOPS ref. [2]).
// Atmosphere and speed: CONOPS ASM-02, ASM-03.
#pragma once

namespace aerovv::sim::airframe {

constexpr double kMass = 11.0;          // kg            [mavsim]
constexpr double kJy = 1.135;           // kg m^2        [mavsim]
constexpr double kS = 0.55;             // m^2           [mavsim]
constexpr double kChord = 0.18994;      // m             [mavsim]

constexpr double kCL0 = 0.23;           // -             [mavsim]
constexpr double kCLalpha = 5.61;       // 1/rad         [mavsim]
constexpr double kCLq = 7.95;           // 1/rad         [mavsim]
constexpr double kCLde = 0.13;          // 1/rad         [mavsim]
constexpr double kCm0 = 0.0135;         // -             [mavsim]
constexpr double kCmalpha = -2.74;      // 1/rad         [mavsim]
constexpr double kCmq = -38.21;         // 1/rad         [mavsim]
constexpr double kCmde = -0.99;         // 1/rad         [mavsim]
constexpr double kStallBlendM = 50.0;   // -  sigmoid steepness "M"    [mavsim]
constexpr double kStallAlpha0 = 0.47;   // rad stall-blend angle "alpha0" [mavsim]

constexpr double kRho = 1.225;          // kg/m^3  ISA sea level (ASM-03)
constexpr double kG = 9.80665;          // m/s^2   ISA standard gravity (ASM-03)
constexpr double kV = 25.0;             // m/s     trim airspeed, held constant (ASM-02, ASM-04)

constexpr double kQbar = 0.5 * kRho * kV * kV;  // Pa, dynamic pressure

}  // namespace aerovv::sim::airframe
