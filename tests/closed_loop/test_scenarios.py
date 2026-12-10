"""Closed-loop requirement-based tests (HLR / SYS level), one per test procedure.

Each test runs the C++ sim (plant + sensors + actuator + fault injector + unmodified
flight software) on a scenario file and judges the log against the acceptance
criteria in requirements/*.yaml. Procedures: docs/test_procedures/TP-nnn.md.
"""
import math
from pathlib import Path

import pytest

from conftest import (ACTUATOR_MODEL_GAIN, ACTUATOR_RATE_MIN, CMD_RATE_STEP, DE_MAX, DE_TRIM, DEGRADED, DEGRADED_LIMIT, MISCOMPARE_FRAMES,
                      MISCOMPARE_THRESHOLD, NORMAL, FALLBACK, SRC_ELEV, SRC_NONE, SRC_Q,
                      SRC_THETA, T, TOL_HOLD)


def max_abs_error(log, t0, t1):
    return max(abs(log.theta_ref[i] - log.theta[i]) for i in log.between(t0, t1))


def assert_mode_change(log, t_fault, new_mode, source):
    """Mode unchanged up to and including the first rejected frame; new mode from the next frame on."""
    k = log.idx(t_fault)
    assert all(m == NORMAL for m in log.mode[: k + 1]), "mode changed before confirmation"
    assert all(m == new_mode for m in log.mode[k + 1:]), "mode not entered on 2nd frame or not latched"
    assert all(s == source for s in log.fault_source[k + 1:])
    assert all(s == SRC_NONE for s in log.fault_source[: k + 1])


def test_tp001_nominal_steps(run_scenario, metrics):
    """Nominal +/-5 deg reference steps in Normal mode meet attitude-hold accuracy.

    Verifies: SYS-001, SYS-011, SYS-014, HLR-008, HLR-014, HLR-021, HLR-025, HLR-026
    Procedure: TP-001
    """
    log = run_scenario("tp001_nominal_steps")
    assert all(m == NORMAL for m in log.mode)
    assert all(s == SRC_NONE for s in log.fault_source)
    e1 = max_abs_error(log, 2.0 + 5.0, 16.0 - 0.01)
    e2 = max_abs_error(log, 16.0 + 5.0, 30.0)
    metrics.update(max_err_after_5s_up_deg=math.degrees(e1), max_err_after_5s_down_deg=math.degrees(e2))
    assert e1 <= TOL_HOLD and e2 <= TOL_HOLD
    # display shows the accepted attitude every frame, flag clear (SYS-014)
    assert all(v == 1 for v in log.disp_pitch_valid)
    assert all(f == 0 for f in log.disp_pitch_fail)
    assert all(abs(p - m) < 1e-9 for p, m in zip(log.disp_pitch, log.theta_meas))


# First rejected frame: F1 at onset (5.00). F2 at 5.01: the sample frozen at onset is
# itself a new sample (fresh counter); the counter first repeats one frame later.
@pytest.mark.parametrize("scenario,t_first_rejected", [("tp002_f1_q_dropout", 5.0),
                                                       ("tp003_f2_q_stale", 5.01)])
def test_tp002_tp003_pitch_rate_loss_degraded(run_scenario, metrics, scenario, t_first_rejected):
    """F1 dropout / F2 stale pitch rate: Degraded on the 2nd rejected frame, controlled within the band.

    Verifies: SYS-002, SYS-003, SYS-004, SYS-011, SYS-012, HLR-001, HLR-003, HLR-005, HLR-009, HLR-013, HLR-015, HLR-016, HLR-022
    Procedure: TP-002, TP-003
    """
    log = run_scenario(scenario)
    assert_mode_change(log, t_first_rejected, DEGRADED, SRC_Q)
    k = log.idx(t_first_rejected + 0.01)
    band = max(abs(log.de_cmd[i] - DE_TRIM) for i in range(k, log.n))
    e_ss = max_abs_error(log, 25.0, 30.0)
    metrics.update(degraded_band_used_rad=band, steady_error_deg=math.degrees(e_ss))
    assert band <= DEGRADED_LIMIT + 1e-12
    assert e_ss <= TOL_HOLD


@pytest.mark.parametrize("scenario", ["tp004_f3_q_out_of_range", "tp004_f3_q_nan", "tp004_f3_q_inf"])
def test_tp004_pitch_rate_corrupt_value(run_scenario, scenario):
    """F3 out-of-range / NaN / inf pitch rate: rejected each frame, Degraded on the 2nd; command stays bounded.

    Verifies: SYS-002, SYS-009, HLR-001, HLR-005, HLR-009, HLR-018
    Procedure: TP-004
    """
    log = run_scenario(scenario)
    assert_mode_change(log, 5.0, DEGRADED, SRC_Q)
    assert all(math.isfinite(u) and abs(u) <= DE_MAX for u in log.de_cmd)


def test_tp004_single_frame_glitch_rides_through(run_scenario):
    """One NaN pitch-rate frame does not change the mode.

    Verifies: SYS-002, HLR-005
    Procedure: TP-004
    """
    log = run_scenario("tp004_single_frame_glitch")
    assert log.q_meas[log.idx(5.0)] != log.q_meas[log.idx(5.0)]  # NaN injected
    assert all(m == NORMAL for m in log.mode)


def test_tp005_attitude_invalid_fallback_and_display(run_scenario):
    """F4 attitude invalid: Fallback on the 2nd frame, trim command, pitch removed from the 1st frame.

    Verifies: SYS-005, SYS-007, SYS-012, SYS-013, HLR-002, HLR-006, HLR-010, HLR-013, HLR-017, HLR-023, HLR-024
    Procedure: TP-005
    """
    log = run_scenario("tp005_f4_theta_invalid")
    assert_mode_change(log, 10.0, FALLBACK, SRC_THETA)
    k = log.idx(10.0)
    assert all(log.de_cmd[i] == DE_TRIM for i in range(k + 1, log.n))
    assert all(log.disp_pitch_valid[i] == 1 and log.disp_pitch_fail[i] == 0 for i in range(k))
    assert all(log.disp_pitch_valid[i] == 0 and log.disp_pitch_fail[i] == 1 and log.disp_pitch[i] == 0.0
               for i in range(k, log.n))


def test_tp006_elevator_stuck_fallback(run_scenario, metrics):
    """F5 elevator stuck: Fallback exactly when the miscompare has persisted for 4 frames (CR-003).

    Verifies: SYS-006, SYS-007, SYS-012, HLR-007, HLR-011, HLR-020
    Procedure: TP-006
    """
    log = run_scenario("tp006_f5_elevator_stuck")
    # independent re-computation of the monitor from the log (expected-position model, HLR-020)
    count, k_expected, expected = 0, None, DE_TRIM
    for i in range(1, log.n):
        expected += ACTUATOR_MODEL_GAIN * (log.de_cmd[i - 1] - expected)
        bad = abs(log.de_pos[i] - expected) > MISCOMPARE_THRESHOLD
        count = count + 1 if bad else 0
        if count == MISCOMPARE_FRAMES:
            k_expected = i
            break
    assert k_expected is not None, "stuck elevator never produced a confirmable miscompare"
    assert all(m == NORMAL for m in log.mode[:k_expected])
    assert all(m == FALLBACK for m in log.mode[k_expected:])
    assert all(s == SRC_ELEV for s in log.fault_source[k_expected:])
    metrics.update(detection_time_s=round(k_expected * 0.01 - 5.0, 2))


def test_tp007_large_command_saturates_without_fault(run_scenario, metrics):
    """F6 large reference step: elevator saturates, no fault declared, recovers.

    Verifies: SYS-009, SYS-010, HLR-018, HLR-019, HLR-020
    Procedure: TP-007
    """
    log = run_scenario("tp007_f6_saturation")
    assert all(m == NORMAL for m in log.mode)
    assert all(abs(u) <= DE_MAX for u in log.de_cmd)
    saturated = sum(1 for u in log.de_cmd if abs(u) >= DE_MAX - 1e-12)
    e_end = max_abs_error(log, 25.0, 30.0)
    metrics.update(saturated_frames=saturated, saturation_time_s=round(saturated * 0.01, 2),
                   error_after_recovery_deg=math.degrees(e_end))
    assert saturated > 0, "scenario did not reach saturation"
    assert e_end <= TOL_HOLD


SCENARIO_NAMES = sorted(p.stem for p in (Path(__file__).resolve().parent / "scenarios").glob("*.json"))


@pytest.mark.parametrize("scenario", SCENARIO_NAMES)
def test_tp007_command_rate_limited_in_every_scenario(run_scenario, scenario):
    """Every scenario: the command never changes by more than 0.03554 rad per frame, and the
    elevator's average slew over a frame stays within the actuator's allocated rate (CR-006).

    Verifies: SYS-015, HLR-027
    Procedure: TP-007
    """
    log = run_scenario(scenario)
    # The log stores 9 significant digits (%.9g, sim_main.cpp); for |value| < 1 that is
    # a rounding of at most 5e-10 rad per value, so a difference carries at most 1e-9.
    # LOG_TOL keeps a 10x margin over that.
    log_tol = 1e-8
    steps = [abs(log.de_cmd[i] - log.de_cmd[i - 1]) for i in range(1, log.n)]
    assert max(steps) <= CMD_RATE_STEP + log_tol
    slews = [abs(log.de_pos[i] - log.de_pos[i - 1]) / T for i in range(1, log.n)]
    assert max(slews) <= ACTUATOR_RATE_MIN + log_tol / T


def test_tp008_slow_attitude_drift_not_detected(run_scenario, metrics):
    """F7 slow attitude bias: not detectable by design (residual risk R-01); display shows the biased value.

    Verifies: SYS-014
    Procedure: TP-008
    """
    log = run_scenario("tp008_f7_theta_drift")
    assert all(m == NORMAL for m in log.mode)          # no detection: expected (R-01)
    assert all(v == 1 for v in log.disp_pitch_valid)    # biased value is valid-looking
    i = log.n - 1
    true_dev = math.degrees(log.theta[i] - log.theta_ref[i])
    metrics.update(true_attitude_error_at_end_deg=true_dev,
                   sensor_bias_at_end_deg=math.degrees(log.theta_meas[i] - log.theta[i]))
    assert true_dev < -4.0   # aircraft follows the biased sensor: the hazard is real


@pytest.mark.parametrize("scenario,mode,source", [("tp009_latch_q", DEGRADED, SRC_Q),
                                                   ("tp009_latch_theta", FALLBACK, SRC_THETA)])
def test_tp009_modes_latch_after_fault_clears(run_scenario, scenario, mode, source):
    """Intermittent fault (5-6 s): mode stays latched after the fault clears; attitude display stays removed.

    Verifies: SYS-008, HLR-012, HLR-024
    Procedure: TP-009
    """
    log = run_scenario(scenario)
    assert_mode_change(log, 5.0, mode, source)
    if mode == FALLBACK:
        k = log.idx(6.0)
        assert all(log.theta_valid[i] == 1 for i in range(k, log.n))      # samples healthy again
        assert all(log.disp_pitch_valid[i] == 0 for i in range(k, log.n))  # still removed


def test_tp010_invalid_reference_held(run_scenario):
    """NaN reference from 8 s: the last valid reference is held and no mode change occurs.

    Verifies: HLR-004
    Procedure: TP-010
    """
    log = run_scenario("tp010_reference_invalid")
    assert all(m == NORMAL for m in log.mode)
    held = log.theta_ref[log.idx(7.99)]
    assert max(abs(held - log.theta[i]) for i in log.between(10.0, 15.0)) <= TOL_HOLD
    assert all(math.isfinite(u) for u in log.de_cmd)


def test_tp011_fast_actuator_no_false_miscompare(run_scenario, metrics):
    """Healthy actuator at the fast end of the allocation (tau = 0.008176 s): steps and saturation, no fault.

    Verifies: SYS-006, SYS-010, HLR-007, HLR-020
    Procedure: TP-011
    """
    log = run_scenario("tp011_fast_actuator")
    assert all(m == NORMAL for m in log.mode)
    expected, worst = DE_TRIM, 0.0
    for i in range(1, log.n):
        expected += ACTUATOR_MODEL_GAIN * (log.de_cmd[i - 1] - expected)
        worst = max(worst, abs(log.de_pos[i] - expected))
    saturated = sum(1 for u in log.de_cmd if abs(u) >= DE_MAX - 1e-12)
    metrics.update(max_position_minus_expected_rad=worst, saturated_frames=saturated)
    assert saturated > 0
