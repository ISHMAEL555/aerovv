#include "validation.hpp"

#include <cmath>

#include "config.hpp"

namespace aerovv::fsw {

// Implements: LLR-001
bool is_finite(double x) {
    return std::isfinite(x);
}

// Implements: LLR-002
bool q_in_range(double q) {
    return (q > -cfg::kQFullScale) && (q < cfg::kQFullScale);
}

// Implements: LLR-003
bool theta_in_range(double x) {
    return (x >= -cfg::kThetaMax) && (x <= cfg::kThetaMax);
}

// Implements: LLR-004
bool is_fresh(FreshnessState& state, std::uint32_t seq) {
    // Unsigned arithmetic wraps, so 0xFFFFFFFF + 1 == 0 (LLR-004).
    const std::uint32_t next_seq = static_cast<std::uint32_t>(state.last_seq + 1U);
    const bool fresh = (!state.has_seq) || (seq == next_seq);
    state.last_seq = seq;
    state.has_seq = true;
    return fresh;
}

// Implements: LLR-005
bool accept_q(const SensorSample& sample, FreshnessState& state) {
    const bool fresh = is_fresh(state, sample.seq);  // always evaluated (LLR-005)
    return sample.valid && is_finite(sample.value) && q_in_range(sample.value) && fresh;
}

// Implements: LLR-006
bool accept_theta(const SensorSample& sample, FreshnessState& state) {
    const bool fresh = is_fresh(state, sample.seq);  // always evaluated (LLR-006)
    return sample.valid && is_finite(sample.value) && theta_in_range(sample.value) && fresh;
}

// Implements: LLR-007
double hold_value(bool accepted, double value, double held) {
    return accepted ? value : held;
}

// Implements: LLR-008
double select_reference(double ref, double held_ref) {
    return (is_finite(ref) && theta_in_range(ref)) ? ref : held_ref;
}

}  // namespace aerovv::fsw
