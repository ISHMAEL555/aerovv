#include "controller.hpp"

#include "config.hpp"

namespace aerovv::fsw {

// Implements: LLR-014
double clamp(double x, double lo, double hi) {
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

// Implements: LLR-015, LLR-016
// Sign: positive de is trailing-edge down (nose-down), CONOPS §3. A positive
// attitude error (nose-up wanted) therefore lowers the command below trim.
double normal_law(double theta_ref, double theta, double q, double& integral) {
    const double e = theta_ref - theta;
    const double candidate = integral + e * cfg::kFramePeriod;
    const double u_candidate = cfg::kDeTrim - cfg::kKp * e - cfg::kKi * candidate + cfg::kKq * q;
    if ((u_candidate >= -cfg::kDeMax) && (u_candidate <= cfg::kDeMax)) {
        integral = candidate;
        return u_candidate;
    }
    return cfg::kDeTrim - cfg::kKp * e - cfg::kKi * integral + cfg::kKq * q;
}

// Implements: LLR-017
double degraded_law(double theta_ref, double theta) {
    const double u = cfg::kDeTrim - cfg::kKpDegraded * (theta_ref - theta);
    return clamp(u, cfg::kDeTrim - cfg::kDegradedLimit, cfg::kDeTrim + cfg::kDegradedLimit);
}

// Implements: LLR-018
double compute_command(Mode mode, double theta_ref, double theta, double q, double& integral) {
    double u;
    if (mode == Mode::Normal) {
        u = normal_law(theta_ref, theta, q, integral);
    } else if (mode == Mode::Degraded) {
        u = degraded_law(theta_ref, theta);
    } else {
        u = cfg::kDeTrim;  // Fallback mode (HLR-017)
    }
    return clamp(u, -cfg::kDeMax, cfg::kDeMax);
}

// Implements: LLR-025
double rate_limit(double cmd, double cmd_prev) {
    return cmd_prev + clamp(cmd - cmd_prev, -cfg::kCmdRateStep, cfg::kCmdRateStep);
}

}  // namespace aerovv::fsw
