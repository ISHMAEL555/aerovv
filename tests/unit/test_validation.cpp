// Unit tests: validation component (LLR-001..LLR-008).
// Expected values come from the requirement text (requirements/llr.yaml).

#include <gtest/gtest.h>

#include <cfloat>
#include <cmath>
#include <limits>

#include "config.hpp"
#include "validation.hpp"

using namespace aerovv::fsw;
namespace cfg = aerovv::fsw::cfg;

namespace {
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
constexpr double kInf = std::numeric_limits<double>::infinity();
FreshnessState fresh_state() { return FreshnessState{0U, false}; }
}  // namespace

// Verifies: LLR-001
TEST(Validation, TC_001_Normal_is_finite_accepts_finite_values) {
    EXPECT_TRUE(is_finite(0.0));
    EXPECT_TRUE(is_finite(1e300));
    EXPECT_TRUE(is_finite(-1e300));
    EXPECT_TRUE(is_finite(DBL_MIN));
    EXPECT_TRUE(is_finite(-DBL_MIN));
}

// Verifies: LLR-001
TEST(Validation, TC_002_Robustness_is_finite_rejects_nan_and_inf) {
    EXPECT_FALSE(is_finite(kNaN));
    EXPECT_FALSE(is_finite(kInf));
    EXPECT_FALSE(is_finite(-kInf));
    EXPECT_TRUE(is_finite(DBL_MAX));          // largest finite value is finite
    EXPECT_TRUE(is_finite(DBL_TRUE_MIN));     // subnormal is finite
}

// Verifies: LLR-002
TEST(Validation, TC_003_Normal_q_in_range_inside_full_scale) {
    EXPECT_TRUE(q_in_range(0.0));
    EXPECT_TRUE(q_in_range(1.0));
    EXPECT_TRUE(q_in_range(cfg::kQFullScale - 1e-9));
    EXPECT_TRUE(q_in_range(-cfg::kQFullScale + 1e-9));
}

// Verifies: LLR-002
TEST(Validation, TC_004_Robustness_q_in_range_rejects_full_scale_and_beyond) {
    EXPECT_FALSE(q_in_range(cfg::kQFullScale));    // exactly full scale: saturated
    EXPECT_FALSE(q_in_range(-cfg::kQFullScale));
    EXPECT_FALSE(q_in_range(cfg::kQFullScale + 1e-9));
    EXPECT_FALSE(q_in_range(-cfg::kQFullScale - 1e-9));
    EXPECT_FALSE(q_in_range(kInf));
    EXPECT_FALSE(q_in_range(-kInf));
    EXPECT_FALSE(q_in_range(kNaN));
}

// Verifies: LLR-003
TEST(Validation, TC_005_Normal_theta_in_range_inclusive_bounds) {
    EXPECT_TRUE(theta_in_range(0.0));
    EXPECT_TRUE(theta_in_range(cfg::kThetaMax));
    EXPECT_TRUE(theta_in_range(-cfg::kThetaMax));
    EXPECT_TRUE(theta_in_range(0.05344));
}

// Verifies: LLR-003
TEST(Validation, TC_006_Robustness_theta_in_range_just_outside) {
    EXPECT_FALSE(theta_in_range(std::nextafter(cfg::kThetaMax, 2.0)));
    EXPECT_FALSE(theta_in_range(std::nextafter(-cfg::kThetaMax, -2.0)));
    EXPECT_FALSE(theta_in_range(kNaN));
    EXPECT_FALSE(theta_in_range(kInf));
}

// Verifies: LLR-004
TEST(Validation, TC_007_Normal_is_fresh_new_counters) {
    FreshnessState s = fresh_state();
    EXPECT_TRUE(is_fresh(s, 1U));  // first call: no counter recorded
    EXPECT_TRUE(is_fresh(s, 2U));
    EXPECT_TRUE(is_fresh(s, 3U));
    EXPECT_EQ(s.last_seq, 3U);
    EXPECT_TRUE(s.has_seq);
}

// Verifies: LLR-004
TEST(Validation, TC_008_Robustness_is_fresh_repeat_and_wrap) {
    FreshnessState s = fresh_state();
    EXPECT_TRUE(is_fresh(s, 7U));
    EXPECT_FALSE(is_fresh(s, 7U));            // repeated counter: stale
    EXPECT_TRUE(is_fresh(s, 8U));
    EXPECT_FALSE(is_fresh(s, 0xFFFFFFFEU));   // not 8 + 1: rejected, but recorded (CR-005)
    EXPECT_TRUE(is_fresh(s, 0xFFFFFFFFU));    // recorded + 1
    EXPECT_TRUE(is_fresh(s, 0U));             // wrap: 0xFFFFFFFF + 1 == 0 (mod 2^32)
    EXPECT_EQ(s.last_seq, 0U);
}

// Verifies: LLR-004
TEST(Validation, TC_049_Robustness_is_fresh_skip_backward_reset_resync) {
    FreshnessState s = fresh_state();
    EXPECT_TRUE(is_fresh(s, 100U));           // first call: any counter is fresh
    EXPECT_FALSE(is_fresh(s, 102U));          // one sample skipped (+2)
    EXPECT_TRUE(is_fresh(s, 103U));           // re-synchronised on the next one
    EXPECT_FALSE(is_fresh(s, 98U));           // backward jump (old sample)
    EXPECT_FALSE(is_fresh(s, 104U));          // 104 is not 98 + 1: second rejection
    EXPECT_TRUE(is_fresh(s, 105U));
    EXPECT_FALSE(is_fresh(s, 0U));            // sensor reset to 0
    EXPECT_TRUE(is_fresh(s, 1U));             // counts on from the reset
    EXPECT_EQ(s.last_seq, 1U);
}

// Verifies: LLR-005
TEST(Validation, TC_009_Normal_accept_q_good_sample) {
    FreshnessState s = fresh_state();
    EXPECT_TRUE(accept_q({0.1, true, 1U}, s));
    EXPECT_TRUE(accept_q({-0.1, true, 2U}, s));
}

// Verifies: LLR-005
TEST(Validation, TC_010_Robustness_accept_q_each_failure_rejects) {
    FreshnessState s = fresh_state();
    EXPECT_FALSE(accept_q({0.1, false, 1U}, s));                    // flag false
    EXPECT_FALSE(accept_q({0.1, true, 1U}, s));                     // counter recorded above: stale
    EXPECT_FALSE(accept_q({kNaN, true, 2U}, s));                    // NaN
    EXPECT_FALSE(accept_q({kInf, true, 3U}, s));                    // +inf
    EXPECT_FALSE(accept_q({-kInf, true, 4U}, s));                   // -inf
    EXPECT_FALSE(accept_q({cfg::kQFullScale, true, 5U}, s));        // at full scale
    EXPECT_FALSE(accept_q({-cfg::kQFullScale - 1.0, true, 6U}, s)); // beyond full scale
    EXPECT_TRUE(accept_q({0.0, true, 7U}, s));                      // recovers on a good sample
}

// Verifies: LLR-006
TEST(Validation, TC_011_Normal_accept_theta_good_sample) {
    FreshnessState s = fresh_state();
    EXPECT_TRUE(accept_theta({0.05, true, 1U}, s));
    EXPECT_TRUE(accept_theta({cfg::kThetaMax, true, 2U}, s));
}

// Verifies: LLR-006
TEST(Validation, TC_012_Robustness_accept_theta_each_failure_rejects) {
    FreshnessState s = fresh_state();
    EXPECT_FALSE(accept_theta({0.05, false, 1U}, s));               // flag false
    EXPECT_FALSE(accept_theta({0.05, true, 1U}, s));                // stale (counter recorded)
    EXPECT_FALSE(accept_theta({kNaN, true, 2U}, s));
    EXPECT_FALSE(accept_theta({kInf, true, 3U}, s));
    EXPECT_FALSE(accept_theta({std::nextafter(cfg::kThetaMax, 2.0), true, 4U}, s));
    EXPECT_TRUE(accept_theta({0.0, true, 5U}, s));
}

// Verifies: LLR-007
TEST(Validation, TC_013_Normal_hold_value_passes_accepted_value) {
    EXPECT_EQ(hold_value(true, 0.2, 0.1), 0.2);
    EXPECT_EQ(hold_value(true, -0.3, 0.1), -0.3);
}

// Verifies: LLR-007
TEST(Validation, TC_014_Robustness_hold_value_keeps_held_on_reject) {
    EXPECT_EQ(hold_value(false, 0.2, 0.1), 0.1);
    EXPECT_EQ(hold_value(false, kNaN, 0.1), 0.1);   // rejected NaN never passes through
    EXPECT_EQ(hold_value(false, kInf, -0.4), -0.4);
}

// Verifies: LLR-008
TEST(Validation, TC_015_Normal_select_reference_valid) {
    EXPECT_EQ(select_reference(0.1, 0.05), 0.1);
    EXPECT_EQ(select_reference(cfg::kThetaMax, 0.05), cfg::kThetaMax);  // inclusive bound
    EXPECT_EQ(select_reference(-0.2, 0.05), -0.2);
}

// Verifies: LLR-008
TEST(Validation, TC_016_Robustness_select_reference_invalid_holds) {
    EXPECT_EQ(select_reference(kNaN, 0.05), 0.05);
    EXPECT_EQ(select_reference(kInf, 0.05), 0.05);
    EXPECT_EQ(select_reference(-kInf, 0.05), 0.05);
    EXPECT_EQ(select_reference(std::nextafter(cfg::kThetaMax, 2.0), 0.05), 0.05);
    EXPECT_EQ(select_reference(-2.0, 0.05), 0.05);
}
