// Display output component (HLR-021..025).
#pragma once

#include "types.hpp"

namespace aerovv::fsw {

DisplayOutput make_display(Mode mode, FaultSource source, bool theta_accepted, double theta,
                           bool theta_fault_latched);

}  // namespace aerovv::fsw
