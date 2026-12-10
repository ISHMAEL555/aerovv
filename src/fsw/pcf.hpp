// PCF frame executive (HLR-026): one call to step() per 0.01 s frame.
#pragma once

#include "monitor.hpp"
#include "types.hpp"
#include "validation.hpp"

namespace aerovv::fsw {

struct PcfState {
    Mode mode;
    FaultSource source;
    double integral;
    PersistenceCounter q_count;
    PersistenceCounter theta_count;
    PersistenceCounter elevator_count;
    FreshnessState q_fresh;
    FreshnessState theta_fresh;
    double q_held;
    double theta_held;
    double ref_held;
    double de_cmd_prev;
    double de_expected;
    bool theta_latch;
};

class Pcf {
public:
    Pcf();
    void reset();
    FswOutputs step(const FswInputs& in);
    const PcfState& state() const;

private:
    PcfState s_;
};

}  // namespace aerovv::fsw
