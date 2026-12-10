// Monitor component: persistence confirmation, expected elevator position and
// elevator miscompare (HLR-005..007, HLR-020).
#pragma once

#include <cstdint>

namespace aerovv::fsw {

struct PersistenceCounter {
    std::uint8_t count;
};

bool persistence_update(PersistenceCounter& counter, bool bad, std::uint8_t n);
double expected_position_update(double de_expected, double de_cmd_prev);
bool miscompare_frame(double de_pos, double de_expected);

}  // namespace aerovv::fsw
