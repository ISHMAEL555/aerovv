// Validation component: per-frame sample acceptance and hold (HLR-001..004).
#pragma once

#include <cstdint>

#include "types.hpp"

namespace aerovv::fsw {

// Sequence-counter freshness state for one sensor (LLR-004).
struct FreshnessState {
    std::uint32_t last_seq;
    bool has_seq;
};

bool is_finite(double x);
bool q_in_range(double q);
bool theta_in_range(double x);
bool is_fresh(FreshnessState& state, std::uint32_t seq);
bool accept_q(const SensorSample& sample, FreshnessState& state);
bool accept_theta(const SensorSample& sample, FreshnessState& state);
double hold_value(bool accepted, double value, double held);
double select_reference(double ref, double held_ref);

}  // namespace aerovv::fsw
