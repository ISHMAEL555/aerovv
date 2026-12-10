#include "mode_manager.hpp"

namespace aerovv::fsw {

// Implements: LLR-012
Mode next_mode(Mode mode, const FaultFlags& faults) {
    if (faults.pitch_attitude || faults.elevator || (mode == Mode::Fallback)) {
        return Mode::Fallback;
    }
    if (faults.pitch_rate || (mode == Mode::Degraded)) {
        return Mode::Degraded;
    }
    return Mode::Normal;
}

// Implements: LLR-013
FaultSource next_fault_source(Mode old_mode, Mode new_mode, const FaultFlags& faults,
                              FaultSource source) {
    if (new_mode == old_mode) {
        return source;
    }
    if (faults.pitch_attitude) {
        return FaultSource::PitchAttitude;
    }
    if (faults.elevator) {
        return FaultSource::Elevator;
    }
    return FaultSource::PitchRate;
}

}  // namespace aerovv::fsw
