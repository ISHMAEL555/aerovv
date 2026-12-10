// Unit tests: monitor (LLR-009, LLR-010) and mode manager (LLR-012, LLR-013).

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

#include "config.hpp"
#include "mode_manager.hpp"
#include "monitor.hpp"

using namespace aerovv::fsw;
namespace cfg = aerovv::fsw::cfg;

// Verifies: LLR-009
TEST(Monitor, TC_017_Normal_persistence_confirms_on_second_bad_frame) {
    PersistenceCounter c{0U};
    EXPECT_FALSE(persistence_update(c, true, 2U));
    EXPECT_TRUE(persistence_update(c, true, 2U));
    EXPECT_FALSE(persistence_update(c, false, 2U));  // good frame resets
    EXPECT_EQ(c.count, 0U);
}

// Verifies: LLR-009
TEST(Monitor, TC_018_Robustness_persistence_interrupted_and_saturating) {
    PersistenceCounter c{0U};
    EXPECT_FALSE(persistence_update(c, true, 2U));
    EXPECT_FALSE(persistence_update(c, false, 2U));
    EXPECT_FALSE(persistence_update(c, true, 2U));   // bad, good, bad: not confirmed
    for (int i = 0; i < 1000; ++i) {
        EXPECT_TRUE(persistence_update(c, true, 2U) || i == 0);
    }
    EXPECT_EQ(c.count, 2U);  // saturates at n, no overflow
    PersistenceCounter c3{0U};
    EXPECT_FALSE(persistence_update(c3, true, 3U));
    EXPECT_FALSE(persistence_update(c3, true, 3U));
    EXPECT_TRUE(persistence_update(c3, true, 3U));   // n = 3 needs three
}

// Verifies: LLR-010
TEST(Monitor, TC_019_Normal_miscompare_agreeing_position) {
    EXPECT_FALSE(miscompare_frame(-0.1343, -0.1343));
    EXPECT_FALSE(miscompare_frame(0.05, 0.0));    // within 0.10 rad of the expected position
    EXPECT_FALSE(miscompare_frame(-0.09, 0.0));
}

// Verifies: LLR-010
TEST(Monitor, TC_020_Robustness_miscompare_threshold_and_nonfinite) {
    const double th = cfg::kMiscompareThreshold;
    EXPECT_FALSE(miscompare_frame(th, 0.0));                    // exactly at threshold: not a miscompare
    EXPECT_TRUE(miscompare_frame(std::nextafter(th, 1.0), 0.0)); // just above
    EXPECT_TRUE(miscompare_frame(-std::nextafter(th, 1.0), 0.0));
    EXPECT_TRUE(miscompare_frame(std::numeric_limits<double>::quiet_NaN(), 0.0));
    EXPECT_TRUE(miscompare_frame(std::numeric_limits<double>::infinity(), 0.0));
    EXPECT_TRUE(miscompare_frame(-std::numeric_limits<double>::infinity(), 0.0));
}

// Verifies: LLR-024
TEST(Monitor, TC_047_Normal_expected_position_first_order_response) {
    double x = 0.0;
    const double c = 0.2;
    for (int k = 1; k <= 5; ++k) {
        x = expected_position_update(x, c);
        EXPECT_NEAR(x, c * (1.0 - std::pow(0.44246, k)), 1e-5);  // value from LLR-024 acceptance
    }
    EXPECT_EQ(expected_position_update(-0.1343, -0.1343), -0.1343);  // no change at equilibrium
}

// Verifies: LLR-024
TEST(Monitor, TC_048_Robustness_expected_position_full_range_converges) {
    double x = -cfg::kDeMax;
    for (int k = 0; k < 200; ++k) {
        x = expected_position_update(x, cfg::kDeMax);
        EXPECT_TRUE(std::isfinite(x));
        EXPECT_LE(x, cfg::kDeMax);
        EXPECT_GE(x, -cfg::kDeMax);
    }
    EXPECT_NEAR(x, cfg::kDeMax, 1e-12);
    EXPECT_NEAR(expected_position_update(0.0, 1.0), 0.55754, 1e-12);  // gain from LLR-024
}

namespace {
FaultFlags flags(bool q, bool th, bool el) { return FaultFlags{q, th, el}; }
}  // namespace

// Verifies: LLR-012
TEST(ModeManager, TC_021_Normal_next_mode_single_faults) {
    EXPECT_EQ(next_mode(Mode::Normal, flags(false, false, false)), Mode::Normal);
    EXPECT_EQ(next_mode(Mode::Normal, flags(true, false, false)), Mode::Degraded);
    EXPECT_EQ(next_mode(Mode::Normal, flags(false, true, false)), Mode::Fallback);
    EXPECT_EQ(next_mode(Mode::Normal, flags(false, false, true)), Mode::Fallback);
}

// Verifies: LLR-012
TEST(ModeManager, TC_022_Robustness_next_mode_all_24_cases_never_recover) {
    for (int m = 0; m < 3; ++m) {
        const Mode mode = static_cast<Mode>(m);
        for (int b = 0; b < 8; ++b) {
            const FaultFlags f = flags((b & 1) != 0, (b & 2) != 0, (b & 4) != 0);
            Mode expected = Mode::Normal;
            if (f.pitch_attitude || f.elevator || mode == Mode::Fallback) {
                expected = Mode::Fallback;
            } else if (f.pitch_rate || mode == Mode::Degraded) {
                expected = Mode::Degraded;
            }
            const Mode got = next_mode(mode, f);
            EXPECT_EQ(got, expected) << "mode " << m << " faults " << b;
            EXPECT_GE(static_cast<int>(got), m);  // never towards Normal
        }
    }
}

// Verifies: LLR-013
TEST(ModeManager, TC_023_Normal_fault_source_single_causes) {
    EXPECT_EQ(next_fault_source(Mode::Normal, Mode::Degraded, flags(true, false, false), FaultSource::None),
              FaultSource::PitchRate);
    EXPECT_EQ(next_fault_source(Mode::Normal, Mode::Fallback, flags(false, true, false), FaultSource::None),
              FaultSource::PitchAttitude);
    EXPECT_EQ(next_fault_source(Mode::Normal, Mode::Fallback, flags(false, false, true), FaultSource::None),
              FaultSource::Elevator);
}

// Verifies: LLR-013
TEST(ModeManager, TC_024_Robustness_fault_source_priority_and_no_change) {
    EXPECT_EQ(next_fault_source(Mode::Normal, Mode::Fallback, flags(true, true, true), FaultSource::None),
              FaultSource::PitchAttitude);
    EXPECT_EQ(next_fault_source(Mode::Normal, Mode::Fallback, flags(true, false, true), FaultSource::None),
              FaultSource::Elevator);
    EXPECT_EQ(next_fault_source(Mode::Degraded, Mode::Fallback, flags(true, true, false), FaultSource::PitchRate),
              FaultSource::PitchAttitude);
    // no mode change: source unchanged even with new faults confirmed
    EXPECT_EQ(next_fault_source(Mode::Fallback, Mode::Fallback, flags(true, true, true), FaultSource::Elevator),
              FaultSource::Elevator);
    EXPECT_EQ(next_fault_source(Mode::Degraded, Mode::Degraded, flags(true, false, false), FaultSource::PitchRate),
              FaultSource::PitchRate);
}
