#include "pcf.hpp"

#include "config.hpp"
#include "controller.hpp"
#include "display_out.hpp"
#include "mode_manager.hpp"

namespace aerovv::fsw {

// Implements: LLR-023 (construction performs reset)
Pcf::Pcf() : s_{} {
    reset();
}

// Implements: LLR-023
void Pcf::reset() {
    s_.mode = Mode::Normal;
    s_.source = FaultSource::None;
    s_.integral = 0.0;
    s_.q_count = PersistenceCounter{0U};
    s_.theta_count = PersistenceCounter{0U};
    s_.elevator_count = PersistenceCounter{0U};
    s_.q_fresh = FreshnessState{0U, false};
    s_.theta_fresh = FreshnessState{0U, false};
    s_.q_held = 0.0;
    s_.theta_held = cfg::kThetaTrim;
    s_.ref_held = cfg::kThetaTrim;
    s_.de_cmd_prev = cfg::kDeTrim;
    s_.de_expected = cfg::kDeTrim;
    s_.theta_latch = false;
}

// Implements: LLR-011, LLR-021, LLR-022, LLR-024
FswOutputs Pcf::step(const FswInputs& in) {
    // 1. validation
    const bool q_ok = accept_q(in.q, s_.q_fresh);
    const bool theta_ok = accept_theta(in.theta, s_.theta_fresh);
    s_.q_held = hold_value(q_ok, in.q.value, s_.q_held);
    s_.theta_held = hold_value(theta_ok, in.theta.value, s_.theta_held);
    s_.ref_held = select_reference(in.theta_ref, s_.ref_held);

    // 2. monitoring (expected position after last frame's command, CR-003)
    s_.de_expected = expected_position_update(s_.de_expected, s_.de_cmd_prev);
    const bool miscompare = miscompare_frame(in.de_pos, s_.de_expected);
    const FaultFlags faults{persistence_update(s_.q_count, !q_ok, cfg::kNConfirm),
                            persistence_update(s_.theta_count, !theta_ok, cfg::kNConfirm),
                            persistence_update(s_.elevator_count, miscompare, cfg::kMiscompareFrames)};
    if (faults.pitch_attitude) {
        s_.theta_latch = true;
    }

    // 3. mode management
    const Mode new_mode = next_mode(s_.mode, faults);
    s_.source = next_fault_source(s_.mode, new_mode, faults, s_.source);
    s_.mode = new_mode;

    // 4. control (uses this frame's mode), then the command rate limit (LLR-025, CR-006)
    const double law = compute_command(s_.mode, s_.ref_held, s_.theta_held, s_.q_held, s_.integral);
    const double cmd = rate_limit(law, s_.de_cmd_prev);

    // 5. display output
    const DisplayOutput display = make_display(s_.mode, s_.source, theta_ok, in.theta.value, s_.theta_latch);

    s_.de_cmd_prev = cmd;
    return FswOutputs{cmd, display};
}

// Implements: LLR-023 (read-only state access, used to verify reset and step state)
const PcfState& Pcf::state() const {
    return s_;
}

}  // namespace aerovv::fsw
