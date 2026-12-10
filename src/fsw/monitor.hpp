// Monitor component: persistence confirmation and elevator miscompare (HLR-005..007, HLR-020).
#pragma once

#include <cstdint>

namespace aerovv::fsw {

struct PersistenceCounter {
    std::uint8_t count;
};

bool persistence_update(PersistenceCounter& counter, bool bad, std::uint8_t n);
bool miscompare_frame(double de_pos, double de_cmd_prev);

}  // namespace aerovv::fsw
