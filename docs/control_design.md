# Control design and monitor constants

| Item | Value |
|---|---|
| Phase | 4 |
| Reproduce | `python3 tools/control_design.py` (gains); `analysis_tests` (AN_001..003, monitor constants) |
| Status | Self-reviewed by Claude; Ishmael review pending |

Every constant in [src/fsw/config.hpp](../src/fsw/config.hpp) that is not in the
[TBD register](tbd_register.md) comes from this document.

---

## 1. Control laws (HLR-014..017)

Sign convention (CONOPS §3): positive δe is trailing-edge down, which pitches nose-down.
e = θ_ref − θ.

| Mode | Law |
|---|---|
| Normal | δe = δe_trim − Kp·e − Ki·∫e + Kq·q (integral by forward Euler at T = 0.01 s, with anti-windup, LLR-016) |
| Degraded | δe = δe_trim − Kp_d·e, clamped to δe_trim ± band (no pitch rate) |
| Fallback | δe = δe_trim |
| All | final clamp to ±0.7854 rad |

The trim feed-forward δe_trim means the integrator only has to remove small residuals.

## 2. Design rules and results

The design model is the linear 3-state model (CONOPS §6.3) plus the actuator lag
(τ = 0.016352 s). Every check is done on the **discrete** loop: 100 Hz zero-order hold,
the actuator, and the integrator exactly as coded.

| Rule | What | Why (design choice, stated) | Result |
|---|---|---|---|
| R1 | Kq gives short-period ζ = 0.707 with the rate damper alone | Classical "well-damped" target for the inner rate loop | **Kq = 0.22253** |
| R2 | Kp: a 5° step (SYS-001 maximum) uses **half** the nose-up travel from trim to −45° | Keeps the specified manoeuvre linear (no saturation); the other half is reserve for the damping term, the integral and disturbances. Saturation then happens only beyond the specification (F6) | **Kp = 3.7307** (5° → 18.65° of 37.31°) |
| R3 | Ki = Kp·ω_c/10, with ω_c the crossover of the P+D loop (14.87 rad/s) | Integrator zero a decade below crossover costs little phase | **Ki = 5.5485** |
| R4 | Kp_d: the largest Degraded gain whose least-damped closed-loop mode is **at least as damped as Normal's** (ζ = 0.384) | Losing the rate gyro must not leave the aircraft less damped than in Normal mode. The cost is a slower response ("reduced gain", CONOPS §1.3) | **Kp_d = 0.43192** |
| R5 | Degraded band = 2 × the largest P-law command for a 5° step (Kp_d × 5°) | Factor 2 is reserve (design choice). Narrower than Normal travel, as CONOPS §1.3 requires | **±0.07538 rad (4.32°)** about trim |

**Checks (targets are design choices: classical 6 dB / 45°):**

| Mode | Gain margin | Phase margin | Crossover | max \|z\| | Least ζ | Result |
|---|---|---|---|---|---|---|
| Normal | 26.87 dB | 59.54° | 14.51 rad/s | 0.9855 | 0.384 | Pass |
| Degraded | 26.80 dB | 94.37° | 0.53 rad/s | 0.9952 | 0.384 | Pass |

**Design history (kept for honesty).**
- **First attempt:** Kp was chosen for a 60° phase margin on the *continuous* loop
  without the actuator. That gave Kp = 7.15, which used almost all the elevator travel
  on a 5° step and had only a **30°** phase margin on the real discrete loop. Rejected.
- **Approach change:** sizing by travel (R2) and checking on the discrete loop fixed
  both problems.
- **Short-period damping:** the closed-loop value of 0.384 is lower than the rate damper
  alone gives (0.707), because closing the attitude loop shifts the short-period roots.
  A flying-qualities floor (MIL-F-8785C) was considered as the criterion, but its table
  could not be verified, so R4 uses the internal "no worse than Normal" criterion
  instead.

**Closed-loop smoke check** (full sim, 5° step, Phase 4): the error is within ±0.5° after
1.48 s (requirement 5 s), with 0.61° overshoot. The peak command is −26.6° and the mode
stays Normal. The formal verification of SYS-001 is closed-loop test TP-001 (Phase 6).

## 3. Sensor-fault confirmation (AN_001)

N_confirm = 2 (TBD register §2.3) must satisfy 2 frames ≤ 50 % of the time to hazard.

**Method:**
- Each sensor fault is injected together with a 5° reference step.
- Sample rejection and hold stay active, but confirmation is disabled, so Normal mode
  stays engaged.
- The analysis measures how long until |α| ≥ α₀ = 0.47 rad.

**Result:** for all 8 cases (q dropout, q stale, q NaN and θ invalid, each with a ±5°
step), α₀ is **not reached within 60 s**. Holding the last good value is benign on this
time scale, so the 20 ms latency is far inside the budget. **N_confirm = 2 confirmed.**

## 4. Elevator miscompare constants (AN_002, AN_003)

> **Superseded by CR-003** (see §4a). The table below is the Phase 4 design, kept as the
> record of why the change was made.

| Constant | Rule | Analysis result | Value |
|---|---|---|---|
| Threshold | ≥ 2 × the largest healthy \|δe_pos − δe_cmd,prev\| in nominal operation (hold, ±5° steps) | Largest healthy error 0.1797 rad, so rule ≥ 0.3594 | **0.36 rad (20.6°)** |
| Frames | > the number of frames a healthy actuator stays above the threshold after a full-range (90°) command step: error after j frames = 1.5708·0.5425^j | 2 frames above 0.36 rad | **3 frames (30 ms)** |

**AN_003 (stuck elevator, ±5° step at onset):** detected after **0.10 s**. The time to
hazard is beyond 60 s, so the result is within budget.

**Known weakness, a candidate for change control in Phase 7.** The monitor compares the
position with the *previous command*. A healthy first-order actuator lags a large
command step, so the threshold has to be large (20.6°). That means a jam is detected
only once the command moves more than 20.6° away from the jammed position:
- AN_003 detects it quickly because the 5° step immediately demands a large command.
- In steady flight with small commands, a jam near trim would stay undetected until the
  controller winds up.

Comparing against a *model* of the expected actuator position would remove the lag from
the error and allow a much smaller threshold.

## 4a. After CR-003: expected-position monitor

The FSW models a healthy actuator:

x_k = x_{k−1} + 0.55754·(δe_cmd,k−1 − x_{k−1})

This is the exact zero-order-hold discretisation of a first-order lag with
τ_m = 0.012264 s, the middle of the actuator allocation [0.008176, 0.016352] s.

| Constant | Rule | Analysis result | Value |
|---|---|---|---|
| Threshold | ≥ 2 × the largest healthy \|δe_pos − x\| in nominal operation, at **both** ends of the τ allocation | 0.0491 rad, so rule ≥ 0.0982 | **0.10 rad (5.7°)** |
| Frames | > the frames a healthy actuator (either end) stays above the threshold after a full-range step | 3 | **4 (40 ms)** |

**Results:**
- Stuck-elevator detection: 0.04 s (AN_003, TP-006); 0.07 s after CR-006 (§4b).
- TP-011, the fast end of the allocation with a 30° step: no false fault. The largest
  healthy error was 0.131 rad, for single frames only.

**Remaining limitation:** a jam is still invisible while the commands keep a healthy
actuator within 0.10 rad of the jammed position. That is now a 5.7° band instead of
20.6°.

## 4b. After CR-006: command rate limit

A realistic actuator slew limit exposed PR-001: the Normal law's command kick on a 5°
step (about 0.33 rad in one frame) outran a servo-speed actuator, which then fell behind
the expected-position model and was declared failed. The FSW now limits the command to
0.03554 rad per frame (TBD register §2.4), so a healthy actuator at the slowest allocated
slew rate never saturates its rate.

- Gains, margins and rules R1–R5 are unchanged: the limit acts only on large, fast
  command changes, never in small-signal operation.
- AN_002 with the limit: largest healthy |δe_pos − x| 0.0137 rad; 0 frames above the
  threshold after a full-range reversal. The 0.10 rad / 4 frames constants are kept.
- Stuck-elevator detection: 0.07 s (was 0.04 s).

## 5. Values not derived here

δe_trim, θ_trim (CONOPS §5); ±45° limit, gyro range, N_confirm, frame rate
([TBD register](tbd_register.md)).
