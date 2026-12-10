// Controller: control laws and command limits (HLR-014..019, HLR-027).
#pragma once

#include "types.hpp"

namespace aerovv::fsw {

double clamp(double x, double lo, double hi);
double normal_law(double theta_ref, double theta, double q, double& integral);
double degraded_law(double theta_ref, double theta);
double compute_command(Mode mode, double theta_ref, double theta, double q, double& integral);
double rate_limit(double cmd, double cmd_prev);

}  // namespace aerovv::fsw
