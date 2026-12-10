// Flight-software configuration: every engineering constant in src/fsw, in one place.
// Each value points to the requirement or derivation that justifies it
// (docs/tbd_register.md, docs/control_design.md, CONOPS §5).
// Floating point is double throughout (decision D5).
#pragma once

#include <cstdint>

namespace aerovv::fsw::cfg {

// Frame period, s. TBD register §2.1 (100 Hz, decision D1); HLR-026.
constexpr double kFramePeriod = 0.01;

// Trim, CONOPS §5.2-5.3. Fallback-mode command (SYS-007, HLR-017) and initial values (LLR-023).
constexpr double kThetaTrim = 0.05344;   // rad
constexpr double kDeTrim = -0.1343;      // rad

// Elevator command limit, rad (+-45 deg). SYS-009, HLR-018; TBD register (source autopilot).
constexpr double kDeMax = 0.7854;

// Largest change of the elevator command between consecutive frames, rad (3.554 rad/s).
// SYS-015, HLR-027, LLR-025; TBD register §2.4 (CR-006): a first-order actuator at either
// end of the tau allocation, following a command that changes by this much every frame,
// never needs more than the allocated slew rate of 6.16 rad/s.
constexpr double kCmdRateStep = 0.03554;

// Pitch-rate full scale, rad/s (250 deg/s). SYS-002, LLR-002; TBD register (MPU-6000 §6.1).
constexpr double kQFullScale = 4.3633;

// Pitch-attitude valid bound, rad (pi/2). SYS-005, LLR-003; Euler pitch range.
constexpr double kThetaMax = 1.5707963267948966;

// Consecutive rejected frames to confirm a sensor fault. SYS-002/005, LLR-009;
// TBD register §2.3 (N_confirm = 2).
constexpr std::uint8_t kNConfirm = 2U;

// Normal-mode gains (HLR-014, LLR-015). docs/control_design.md rules R1-R3.
constexpr double kKp = 3.7307;    // rad/rad      (R2)
constexpr double kKi = 5.5485;    // rad/(rad s)  (R3)
constexpr double kKq = 0.22253;   // rad/(rad/s)  (R1)

// Degraded-mode gain and command band (HLR-015/016, LLR-017). Control design R4, R5.
constexpr double kKpDegraded = 0.43192;      // rad/rad
constexpr double kDegradedLimit = 0.07538;   // rad (4.32 deg) about trim

// Expected elevator position model (CR-003, LLR-024): exact discrete first-order lag
// with zero-order-hold input, time constant at the middle of the actuator allocation
// [0.008176, 0.016352] s: tau_m = 0.012264 s, gain = 1 - exp(-T / tau_m).
constexpr double kActuatorModelGain = 0.55754;

// Elevator miscompare monitor (SYS-006, HLR-007, LLR-010/011), CR-003.
// docs/control_design.md §4: threshold = 2 x largest healthy |position - expected| in
// nominal scenarios at both ends of the allocation; frames = smallest count a healthy
// actuator (either end) never trips on a full-range step. Values from AN_002.
constexpr double kMiscompareThreshold = 0.10;   // rad (5.7 deg); AN_002: 2 x 0.0491 = 0.0982, rounded up
constexpr std::uint8_t kMiscompareFrames = 4U;  // frames (40 ms); AN_002: full-range step above threshold for 3

}  // namespace aerovv::fsw::cfg
