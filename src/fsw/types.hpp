// Interface types of the PCF software item (CONOPS §2.2, IF-01..IF-08).
#pragma once

#include <cstdint>

namespace aerovv::fsw {

// One sensor sample: value, validity flag and sequence counter (IF-02, IF-03).
struct SensorSample {
    double value;
    bool valid;
    std::uint32_t seq;
};

struct FswInputs {
    double theta_ref;     // IF-01, rad
    SensorSample theta;   // IF-02, rad
    SensorSample q;       // IF-03, rad/s
    double de_pos;        // IF-04, rad
};

enum class Mode : std::uint8_t { Normal, Degraded, Fallback };

enum class FaultSource : std::uint8_t { None, PitchRate, PitchAttitude, Elevator };

// Confirmed faults in the current frame (outputs of the monitor).
struct FaultFlags {
    bool pitch_rate;
    bool pitch_attitude;
    bool elevator;
};

// Display output to the GCS primary flight display (IF-06..IF-08).
struct DisplayOutput {
    Mode mode;
    FaultSource fault_source;
    bool pitch_valid;   // false = pitch removed from display
    double pitch;       // rad, 0 when removed
    bool pitch_fail;    // pitch failure flag
};

struct FswOutputs {
    double de_cmd;      // IF-05, rad
    DisplayOutput display;
};

}  // namespace aerovv::fsw
