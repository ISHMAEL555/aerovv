"""Closed-loop requirement-based tests (HLR / SYS level), one per test procedure.

Each test runs the C++ sim (plant + sensors + actuator + fault injector + unmodified
flight software) on a scenario file and judges the log against the acceptance
criteria in requirements/*.yaml. Procedures: docs/test_procedures/TP-nnn.md.
"""
import json
import math
from pathlib import Path

import pytest

from conftest import (ACTUATOR_MODEL_GAIN, ACTUATOR_RATE_MIN, CMD_RATE_STEP, DE_MAX, DE_TRIM, DEGRADED, DEGRADED_LIMIT, MISCOMPARE_FRAMES,
                      MISCOMPARE_THRESHOLD, NORMAL, FALLBACK, SRC_ELEV, SRC_NONE, SRC_Q,
                      SRC_THETA, T, TOL_HOLD)


def max_abs_error(log, t0, t1):
    return max(abs(log.theta_ref[i] - log.theta[i]) for i in log.between(t0, t1))


def performance(log, steps):
    """ER1-10: per step (t0, t1, label): overshoot and settling (to 0.5 deg), peak |q| and
    control effort (peak and RMS |de_cmd - trim|). Recorded only, not judged."""
    m = {}
    for t0, t1, label in steps:
        over, settle = step_overshoot_and_settling(log, t0, t1)
        idx = list(log.between(t0, t1 - T))
        dev = [log.de_cmd[i] - DE_TRIM for i in idx]
        m.update({f"{label}_overshoot_deg": over, f"{label}_settling_s": settle,
                  f"{label}_peak_q_deg_s": math.degrees(max(abs(log.q[i]) for i in idx)),
                  f"{label}_peak_effort_rad": max(abs(d) for d in dev),
                  f"{label}_rms_effort_rad": math.sqrt(sum(d * d for d in dev) / len(dev))})
    return m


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
    metrics.update(performance(log, [(2.0, 16.0, "up"), (16.0, 30.0, "down")]))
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
    FailureModes: FM-01, FM-02a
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
    FailureModes: FM-03
    """
    log = run_scenario(scenario)
    assert_mode_change(log, 5.0, DEGRADED, SRC_Q)
    assert all(math.isfinite(u) and abs(u) <= DE_MAX for u in log.de_cmd)


def test_tp004_single_frame_glitch_rides_through(run_scenario):
    """One NaN pitch-rate frame does not change the mode.

    Verifies: SYS-002, HLR-005
    Procedure: TP-004
    FailureModes: FM-03
    """
    log = run_scenario("tp004_single_frame_glitch")
    assert log.q_meas[log.idx(5.0)] != log.q_meas[log.idx(5.0)]  # NaN injected
    assert all(m == NORMAL for m in log.mode)


def test_tp005_attitude_invalid_fallback_and_display(run_scenario):
    """F4 attitude invalid: Fallback on the 2nd frame, trim command, pitch removed from the 1st frame.

    Verifies: SYS-005, SYS-007, SYS-012, SYS-013, HLR-002, HLR-006, HLR-010, HLR-013, HLR-017, HLR-023, HLR-024
    Procedure: TP-005
    FailureModes: FM-05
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
    FailureModes: FM-07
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

    Verifies: SYS-009, SYS-010, SYS-016, HLR-018, HLR-019, HLR-020
    Procedure: TP-007
    """
    log = run_scenario("tp007_f6_saturation")
    assert all(m == NORMAL for m in log.mode)
    assert all(abs(u) <= DE_MAX for u in log.de_cmd)
    saturated = sum(1 for u in log.de_cmd if abs(u) >= DE_MAX - 1e-12)
    e_end = max_abs_error(log, 25.0, 30.0)
    metrics.update(saturated_frames=saturated, saturation_time_s=round(saturated * 0.01, 2),
                   error_after_recovery_deg=math.degrees(e_end))
    metrics.update(performance(log, [(2.0, 15.0, "step30"), (15.0, 30.0, "back")]))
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
    FailureModes: FM-06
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
    FailureModes: FM-01, FM-05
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

    Verifies: SYS-010, SYS-016, HLR-007, HLR-020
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


# ---------------------------------------------------------------- added by CR-007
ALPHA0 = 0.47  # rad, stall-blend angle of the source aero model: the hazard (TBD register §2.3)


def monitor_confirm_index(log, reported_pos):
    """Independent re-computation of the elevator monitor (HLR-020, SYS-006): first frame
    in which |reported position - expected| > threshold for the 4th consecutive frame."""
    count, expected = 0, DE_TRIM
    for i in range(1, log.n):
        expected += ACTUATOR_MODEL_GAIN * (log.de_cmd[i - 1] - expected)
        count = count + 1 if abs(reported_pos(i) - expected) > MISCOMPARE_THRESHOLD else 0
        if count == MISCOMPARE_FRAMES:
            return i
    return None


def pitch_change_deg(log, t0, dt):
    """Change in pitch attitude (deg) over dt seconds after t0. A dive is the hazard an
    actuator runaway creates; alpha (the stall criterion) can stay well below ALPHA0."""
    return math.degrees(log.theta[log.idx(t0 + dt)] - log.theta[log.idx(t0)])


@pytest.mark.parametrize("scenario", ["tp012_jam_at_offset", "tp012_jam_in_band", "tp012_runaway"])
def test_tp012_actuator_fault_classes(run_scenario, metrics, scenario):
    """Jam at an arbitrary position (outside and inside the 0.10 rad band) and runaway:
    Fallback, source elevator, exactly when the miscompare has persisted for 4 frames;
    never before. The test records when (or whether) that happens, the pitch change in
    the first second and the largest |alpha|. Fallback cannot move a jammed or runaway
    elevator: these are measurements of consequence, not pass criteria.

    Verifies: SYS-006, SYS-012, HLR-007, HLR-011, HLR-013, HLR-020
    Procedure: TP-012
    FailureModes: FM-07, FM-08
    """
    log = run_scenario(scenario)
    k = monitor_confirm_index(log, lambda i: log.de_pos[i])
    end = k if k is not None else log.n
    assert all(m == NORMAL for m in log.mode[:end])
    if k is not None:
        assert all(m == FALLBACK for m in log.mode[k:])
        assert all(s == SRC_ELEV for s in log.fault_source[k:])
    metrics.update(detection_time_s=None if k is None else round(k * T - 5.0, 2),
                   pitch_change_1s_deg=pitch_change_deg(log, 5.0, 1.0),
                   max_abs_alpha_rad=max(abs(a) for a in log.alpha))
    if scenario != "tp012_jam_in_band":
        assert k is not None, "jam outside the band / runaway must be detected"
        assert k * T - 5.0 <= 0.05 + 1e-9, "SYS-006 latency bound: within 0.05 s of onset (CR-008)"


def test_tp012_feedback_bias_nuisance_fallback(run_scenario, metrics):
    """Position-feedback bias of +0.20 rad with a healthy elevator: the monitor sees the
    disagreement and enters Fallback (source elevator) on the 4th frame. It cannot tell a
    feedback fault from an actuator fault (FMEA FM-09), so this is a nuisance Fallback.

    Verifies: SYS-006, SYS-012, HLR-007, HLR-011
    Procedure: TP-012
    FailureModes: FM-09
    """
    log = run_scenario("tp012_feedback_bias")
    onset = log.idx(5.0)
    k = monitor_confirm_index(log, lambda i: log.de_pos[i] + (0.20 if i >= onset else 0.0))
    assert k == onset + MISCOMPARE_FRAMES - 1   # 0.03 s after onset: SYS-006 bound (CR-008)
    assert all(m == NORMAL for m in log.mode[:k])
    assert all(m == FALLBACK for m in log.mode[k:])
    assert all(s == SRC_ELEV for s in log.fault_source[k:])
    metrics.update(detection_time_s=round(k * T - 5.0, 2))


@pytest.mark.parametrize("scenario, changes", [
    ("tp013_q_and_theta", [(5.01, FALLBACK, SRC_THETA)]),
    ("tp013_q_and_elevator", [(5.01, FALLBACK, SRC_ELEV)]),
    ("tp013_q_then_theta", [(5.01, DEGRADED, SRC_Q), (8.01, FALLBACK, SRC_THETA)]),
    ("tp013_theta_then_q", [(5.01, FALLBACK, SRC_THETA)]),
])
def test_tp013_simultaneous_and_sequential_faults(run_scenario, scenario, changes):
    """Several faults: the mode and fault source change exactly at the listed frames and
    nowhere else; simultaneous confirmations give the prioritised source (attitude, then
    elevator, then pitch rate); modes latch.

    Verifies: SYS-008, SYS-012, HLR-010, HLR-011, HLR-012, HLR-013
    Procedure: TP-013
    FailureModes: FM-01, FM-05, FM-09
    """
    log = run_scenario(scenario)
    observed = [(round(i * T, 2), log.mode[i], log.fault_source[i])
                for i in range(1, log.n) if (log.mode[i], log.fault_source[i]) != (log.mode[i - 1], log.fault_source[i - 1])]
    assert observed == changes


@pytest.mark.parametrize("scenario, t_fault", [("tp014_entry_peak_q", 2.14), ("tp014_entry_off_trim", 2.06)])
def test_tp014_fallback_entry_during_transient(run_scenario, metrics, scenario, t_fault):
    """Attitude invalid during a 5 deg step transient, timed so Fallback is entered at the
    peak pitch rate (+5 deg step) or with the command furthest from trim (-5 deg step):
    Fallback on the 2nd frame; the command ramps to trim within the rate limit and then
    holds trim exactly; |alpha| stays below the hazard for the next 10 s.

    Verifies: SYS-005, SYS-007, SYS-015, HLR-010, HLR-017, HLR-027
    Procedure: TP-014
    FailureModes: FM-05
    """
    log = run_scenario(scenario)
    assert_mode_change(log, t_fault, FALLBACK, SRC_THETA)
    k = log.idx(t_fault + T)
    reached = next((i for i in range(k, log.n) if log.de_cmd[i] == DE_TRIM), None)
    assert reached is not None, "command never reached trim"
    assert all(log.de_cmd[i] == DE_TRIM for i in range(reached, log.n))
    assert all(abs(log.de_cmd[i] - log.de_cmd[i - 1]) <= CMD_RATE_STEP + 1e-8 for i in range(k, log.n))
    max_alpha = max(abs(log.alpha[i]) for i in log.between(t_fault + T, t_fault + T + 10.0))
    metrics.update(q_at_entry_deg_s=math.degrees(log.q[k]),
                   cmd_off_trim_at_entry_rad=abs(log.de_cmd[k - 1] - DE_TRIM),
                   frames_to_trim=reached - k, max_abs_alpha_10s_rad=max_alpha)
    assert max_alpha < ALPHA0


@pytest.mark.parametrize("scenario", SCENARIO_NAMES)
def test_tp015_no_false_alarm_before_any_fault(run_scenario, scenario):
    """False-alarm check on every scenario: before the first injected fault (the whole run
    if there is none) the mode stays Normal and no fault source is set. A check, not a
    statistical false-alarm rate.

    Verifies: SYS-010, SYS-016
    Procedure: TP-015
    """
    spec = json.loads((Path(__file__).resolve().parent / "scenarios" / f"{scenario}.json").read_text())
    faults = ([spec["fault"]] if "fault" in spec else []) + spec.get("faults", [])
    t_first = min((f["t_start"] for f in faults), default=math.inf)
    log = run_scenario(scenario)
    pre = [i for i in range(log.n) if i * T < t_first - 5e-7]
    assert pre, "no fault-free frames to check"
    assert all(log.mode[i] == NORMAL and log.fault_source[i] == SRC_NONE for i in pre)



# ---------------------------------------------------------------- added for ER1-20 / ER1-09
Q_FULL_SCALE = 4.3633  # rad/s, SYS-002 rejection bound (MPU-6000 250 deg/s)


def step_overshoot_and_settling(log, t0, t1):
    """Overshoot beyond the new reference (deg) and time from t0 until theta stays within
    0.5 deg of it (s), for the reference step at t0, evaluated up to t1."""
    idx = list(log.between(t0, t1 - T))
    ref, start = log.theta_ref[idx[-1]], log.theta[idx[0]]
    sign = math.copysign(1.0, ref - start)
    over = max((log.theta[i] - ref) * sign for i in idx)
    settle = next(round(i * T - t0, 2) for n, i in enumerate(idx)
                  if all(abs(log.theta[j] - ref) <= TOL_HOLD for j in idx[n:]))
    return math.degrees(over), settle


@pytest.mark.parametrize("scenario, t_step", [("tp016_q_bias", None), ("tp016_q_polarity", 10.0),
                                              ("tp016_q_stuck_hold", 10.0), ("tp016_q_stuck_peak", 2.0)])
def test_tp016_gyro_errors_not_detectable(run_scenario, metrics, scenario, t_step):
    """Gyro bias, polarity reversal, and a value stuck with a live counter: every sample is
    valid, finite, in range and fresh, so SYS-002 gives no rejection and the mode stays
    Normal. The test records what the error does to the aircraft (residual risks R-02, R-03).

    Verifies: SYS-002, HLR-001
    Procedure: TP-016
    FailureModes: FM-04, FM-02b
    """
    log = run_scenario(scenario)
    assert all(abs(q) < Q_FULL_SCALE for q in log.q_meas)   # no rejection condition arises
    assert all(m == NORMAL for m in log.mode)
    late = [abs(log.theta_ref[i] - log.theta[i]) for i in log.between(25.0, 30.0)]
    m = {"max_abs_q_deg_s": math.degrees(max(abs(q) for q in log.q)),
         "max_abs_alpha_rad": max(abs(a) for a in log.alpha),
         "max_abs_error_last_5s_deg": math.degrees(max(late))}
    if t_step is not None and scenario != "tp016_q_polarity":
        m["overshoot_deg"], m["settling_s"] = step_overshoot_and_settling(log, t_step, 30.0)
    if scenario == "tp016_q_bias":
        m["max_abs_error_after_onset_deg"] = math.degrees(
            max(abs(log.theta_ref[i] - log.theta[i]) for i in log.between(5.0, 30.0)))
    metrics.update(m)


def test_tp017_attitude_bias_not_detectable(run_scenario, metrics):
    """Constant attitude bias of 5 deg: valid, in range, fresh, so accepted and displayed as
    valid; the aircraft is held 5 deg off (same end state as F7, residual risk R-01).

    Verifies: SYS-014, HLR-002
    Procedure: TP-017
    FailureModes: FM-06
    """
    log = run_scenario("tp017_theta_bias")
    assert all(m == NORMAL for m in log.mode)
    assert all(v == 1 for v in log.disp_pitch_valid)
    i = log.n - 1
    true_dev = math.degrees(log.theta[i] - log.theta_ref[i])
    metrics.update(true_attitude_error_at_end_deg=true_dev)
    assert true_dev < -4.0


@pytest.mark.parametrize("scenario", ["tp017_latency_1", "tp017_latency_2"])
def test_tp017_sensor_latency_probe(run_scenario, metrics, scenario):
    """Nominal steps with both sensors 1 or 2 frames late: attitude-hold accuracy still met
    and no false alarm. The overshoot and settling time show the latency margin.

    Verifies: SYS-001, SYS-016
    Procedure: TP-017
    """
    log = run_scenario(scenario)
    assert all(m == NORMAL for m in log.mode)
    assert max_abs_error(log, 2.0 + 5.0, 16.0 - 0.01) <= TOL_HOLD
    assert max_abs_error(log, 16.0 + 5.0, 30.0) <= TOL_HOLD
    up = step_overshoot_and_settling(log, 2.0, 16.0)
    down = step_overshoot_and_settling(log, 16.0, 30.0)
    metrics.update(overshoot_up_deg=up[0], settling_up_s=up[1], overshoot_down_deg=down[0], settling_down_s=down[1])
