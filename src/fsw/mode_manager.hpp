// Mode manager: latching transitions and fault source (HLR-008..013).
#pragma once

#include "types.hpp"

namespace aerovv::fsw {

Mode next_mode(Mode mode, const FaultFlags& faults);
FaultSource next_fault_source(Mode old_mode, Mode new_mode, const FaultFlags& faults,
                              FaultSource source);

}  // namespace aerovv::fsw
