#include "monitor.hpp"

#include <cmath>

#include "config.hpp"
#include "validation.hpp"

namespace aerovv::fsw {

// Implements: LLR-009
bool persistence_update(PersistenceCounter& counter, bool bad, std::uint8_t n) {
    if (bad) {
        if (counter.count < n) {
            counter.count = static_cast<std::uint8_t>(counter.count + 1U);
        }
    } else {
        counter.count = 0U;
    }
    return counter.count == n;
}

// Implements: LLR-024
double expected_position_update(double de_expected, double de_cmd_prev) {
    return de_expected + cfg::kActuatorModelGain * (de_cmd_prev - de_expected);
}

// Implements: LLR-010
bool miscompare_frame(double de_pos, double de_expected) {
    if (!is_finite(de_pos)) {
        return true;
    }
    return std::fabs(de_pos - de_expected) > cfg::kMiscompareThreshold;
}

}  // namespace aerovv::fsw
