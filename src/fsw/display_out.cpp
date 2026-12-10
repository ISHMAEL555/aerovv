#include "display_out.hpp"

namespace aerovv::fsw {

// Implements: LLR-019, LLR-020
DisplayOutput make_display(Mode mode, FaultSource source, bool theta_accepted, double theta,
                           bool theta_fault_latched) {
    DisplayOutput d{mode, source, false, 0.0, true};
    if (theta_accepted && !theta_fault_latched) {
        d.pitch_valid = true;
        d.pitch = theta;
        d.pitch_fail = false;
    }
    return d;
}

}  // namespace aerovv::fsw
