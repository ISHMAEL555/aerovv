# TBD register

Every engineering number in this project is resolved here, or listed here as open.
Project rule 3: a value is either derived or sourced (with the reference), or it stays
`TBD-<name>` with the method and the phase that will resolve it.

Status: **Resolved** (value fixed, source or derivation given), **Open** (method and
phase stated).

Frame period T = 0.01 s throughout (R-01 below).

---

## 1. Register

| TBD | Status | Value | Source / derivation | Used in |
|---|---|---|---|---|
| `TBD-frame-rate` | Resolved (P2) | 100 Hz (T = 0.01 s) | §2.1 derivation (phase-lag budget, decision D1) | All timing |
| `TBD-freshness-mechanism` | Resolved (P2) | 32-bit sample sequence counter; a sample is fresh when its counter is the previous frame's + 1 (mod 2³²). Was "differs from" until CR-005 | Decision D2; residual risk R-03 in [FMEA](safety/FMEA.md) | SYS-002, SYS-005, HLR-001, HLR-002 |
| `TBD-theta-valid-range` | Resolved (P2) | −π/2 ≤ θ ≤ π/2 rad | The Euler pitch angle is defined only on this interval, so any value outside it is impossible | SYS-005, HLR-002, HLR-004 |
| `TBD-q-valid-range` | Resolved (P2), confirmed (P3) | \|q\| < 4.3633 rad/s (250 °/s) | Gyro full scale, FS_SEL=0: InvenSense PS-MPU-6000A-00 Rev 3.1 §6.1 [3]. A reading at full scale is saturated, so it is rejected. **P3 check MV_005:** full elevator (±45°) from trim gives max \|q\| = 2.41 rad/s (137.8 °/s), 55 % of full scale | SYS-002, HLR-001 |
| `TBD-q-stale-time`, `TBD-theta-stale-time` | Resolved (P2) | One frame with no change in the sequence counter → that sample is rejected; confirmation follows the persistence rule | Decision D2 | SYS-002, SYS-005 |
| `TBD-q-fault-latency`, `TBD-theta-fault-latency` | Resolved (P2), budget check in P4 | Fault confirmed after **N_confirm = 2** consecutive rejected frames, i.e. mode change at most 0.01 s after the first rejected frame | §2.3 | SYS-002, SYS-005, HLR-005, HLR-006 |
| `TBD-display-fault-latency` | Resolved (P2) | Same frame | The display output is computed after validation in the same frame (HLR-026). Delaying removal would only show data the PCF has already rejected | SYS-013, HLR-023 |
| `TBD-attitude-hold-tolerance` | Resolved (P2) | ±0.5° (±0.008727 rad) | MIL-DTL-9490E §3.1.2.1, attitude hold, smooth air, includes sensor error [1] | SYS-001 |
| `TBD-settling-time` | Resolved (P2) | 5 s | MIL-DTL-9490E §3.1.2.1, MIL-F-8785 Class I–III aircraft [1]. A small UAV is treated as Class I (small, light); this is a judgement | SYS-001 |
| `TBD-ref-step-max` | Resolved (P2) | 5° (0.08727 rad) | MIL-DTL-9490E §3.1.2.1 test condition (5° attitude disturbance) [1], applied here as a reference step | SYS-001 |
| `TBD-elevator-limit` | Resolved (P2) | ±45° (±0.7854 rad) | Elevator command limit in the source autopilot for this airframe: `mavsim_python/controllers/autopilot.py` line 46, `limit=np.radians(45)`, commit `10363e0` [2]. Contains δe_trim = −7.69° | SYS-009, HLR-018 |
| `TBD-miscompare-threshold` | Resolved (P4), changed by CR-003 | 0.10 rad (5.7°) against the expected position (was 0.36 rad against the previous command) | ≥ 2 × the largest healthy \|pos − expected\| in nominal scenarios at both ends of the τ allocation (0.0491 rad), AN_002 | SYS-006, HLR-007, LLR-010 |
| `TBD-miscompare-time` | Resolved (P4), changed by CR-003 | 4 frames (0.04 s) | A full-range step keeps a healthy actuator (either end of the allocation) above the threshold for 3 frames (AN_002); stuck elevator detected in 0.04 s (AN_003, TP-006) | SYS-006, HLR-007, LLR-011 |
| `TBD-actuator-bandwidth` | Resolved (P3), amended by CR-003 | First-order lag, 0.008176 s ≤ τ ≤ 0.016352 s. Sim default τ = 0.016352 s; TP-011 uses 0.008176 s | Requirement **allocated** to the actuator (an item outside the boundary). Upper bound: phase lag at ω_n ≤ 10°, so τ ≤ tan(10°)/10.783 (design allocation). Lower bound (CR-003): half the upper bound, a design allocation that bounds the error of the FSW's expected-position model. No rate limit is modelled (limitation) | `src/sim/actuator.hpp`, `config.hpp` |
| `TBD-actuator-rate` | Resolved (CR-006) | Slew rate ≥ 6.16 rad/s (353 °/s); sim models exactly this lower bound | **Allocated** to the actuator: the slowest rated speed of the reference servo, Hitec HS-5087MH, 0.17 s/60° [4]: (π/3)/0.17. A no-load rating; hinge-moment load is not modelled (limitation). §2.4 | `src/sim/actuator.hpp` |
| `TBD-cmd-rate-limit` | Resolved (CR-006) | 0.03554 rad per frame (3.554 rad/s) | §2.4: largest per-frame command change for which a first-order actuator at either end of the τ allocation never needs more than 6.16 rad/s | SYS-015, HLR-027, LLR-025 |
| `TBD-sensor-noise` | Resolved (P3) | Gyro: white noise, σ = 0.13 °/s. Attitude sensor: none | Gyro: `sensor_parameters.py` [2] (conservative against the MPU-6000's 0.05 °/s-rms [3]). Attitude: **no sourced value, so modelled noise-free; recorded limitation**. Closed-loop accuracy results therefore exclude attitude-sensor noise | `src/sim/sensors.hpp` |
| `TBD-sensor-latency` | Resolved (P3) as an assumption | 0 (sampled at the start of each frame) | Assumption: synchronous sampling, transport delay neglected. Its effect, if present, would add to the 3.09° sampling lag (§2.1) | `src/sim/sensors.hpp` |
| `TBD-sp-match-tolerance` | Resolved (P3) | 0.5 % relative | Estimated error sources: RK4 at 1 ms ~1e-8; crossing interpolation ~1e-4; nonlinearity at 0.001 rad ~1e-4. 0.5 % gives >10× margin and still detects a dropped C_Lq term (~1 % shift in ω_n). Measured: ω_d 0.0006 %, ζ 0.032 %, α gain 0.019 %, q gain 0.065 % | `tests/sim/test_models.cpp` |
| `TBD-kp`, `TBD-ki`, `TBD-kq` | Resolved (P4) | Kp = 3.7307, Ki = 5.5485, Kq = 0.22253 | [Control design](control_design.md) rules R1–R3; discrete-loop GM 26.9 dB, PM 59.5° | HLR-014, LLR-015 |
| `TBD-kp-degraded` | Resolved (P4) | 0.43192 | Control design R4 (least damping ≥ Normal's 0.384); GM 26.8 dB, PM 94.4° | HLR-015, LLR-017 |
| `TBD-degraded-tolerance` | Resolved (P4) | ±0.5° (±0.008727 rad) in steady state | Same static accuracy as Normal (MIL-DTL-9490E §3.1.2.1 [1]). The degraded law keeps trim feed-forward, so the linear steady-state error is zero; the requirement is verified in closed-loop F1–F3 | SYS-003 |
| `TBD-degraded-cmd-limit` | Resolved (P4) | ±0.07538 rad (4.32°) about trim | Control design R5: 2 × Kp_d × 5° | SYS-004, HLR-016, LLR-017 |

---

## 2. Derivations

### 2.1 Frame rate (decision D1)

A digital controller holds its output constant between samples (zero-order hold). On
average this delays the signal by half a frame, T/2. At frequency ω, a pure delay τ
costs a phase of ω·τ.

The fastest dynamics the pitch loop works against are the short-period mode,
ω_n = 10.783 rad/s ([CONOPS](conops.md) §6.4). The phase budget for sampling is set at
**5° (0.08727 rad)**. This is a design allocation, approved as decision D1.

$$\omega_n \frac{T}{2} \le 0.08727 \;\Rightarrow\; T \le \frac{2(0.08727)}{10.783} = 0.01619\ \text{s} \;\Rightarrow\; f \ge 61.8\ \text{Hz}$$

**Chosen: 100 Hz (T = 0.01 s).** That gives a phase lag of 10.783 × 0.005 = 0.0539 rad
(3.09°), inside the budget, with a round frame period. 50 Hz would cost 6.18° and break
the budget.

### 2.2 Gyro range check (to be confirmed in Phase 3)

The PS-MPU-6000A-00 options are ±250, ±500, ±1000 and ±2000 °/s. Using the smallest
range gives the finest resolution. Phase 3 checks that the largest \|q\| the plant can
reach is below 250 °/s: full elevator travel (±45°) applied as a step from trim, using
the linear model. If it is not, the next range up is selected and recorded as a change.

### 2.3 Fault confirmation count (persistence)

Each frame, each sensor sample is either **accepted** or **rejected**:
- A rejected sample is never used. The controller keeps using the last accepted value.
- A fault is **confirmed**, and the mode changes, after N_confirm consecutive rejected
  frames.

N_confirm has two bounds:
- **Lower bound (availability):** one corrupted or missing frame must not cost the
  aircraft its control law. Riding through a single bad frame needs **N_confirm ≥ 2**.
  The one-frame tolerance is a design choice, stated here.
- **Upper bound (safety):** fault detection plus reaction must take no more than 50 %
  of the time from fault onset to the hazard (decision D4).
  - The hazard is α reaching α₀ = 0.47 rad, the stall-blend angle of the source aero
    model [2].
  - The time to the hazard is measured in Phase 4. The closed loop runs with sample
    rejection and hold active but confirmation disabled, so it measures how long the
    aircraft can tolerate the hold.
  - The analysis program links the controller and the plant. Flight code is not
    modified.

**Chosen: N_confirm = 2**, the smallest value that meets the lower bound. This is the
fastest confirmation that still rides through a single glitch. The mode changes in the
frame of the second consecutive rejection, so the latency is 0.01 s after the first
rejected frame. Phase 4 must show that 0.02 s ≤ 50 % of the measured time to hazard. If
it does not, a problem report is raised.

### 2.4 Actuator slew-rate allocation and command rate limit (CR-006)

**Why it is needed (PR-001).** A 5° reference step kicks the Normal-law command by
about 0.33 rad in one frame. A first-order actuator would need 15–30 rad/s to follow it;
a real servo slews at about 6–8 rad/s. When the actuator is slower than the FSW's
expected-position model, a healthy elevator falls more than 0.10 rad behind the model
and is declared failed.

**Actuator allocation.** Reference servo: Hitec HS-5087MH, rated 0.17 s/60° at its lower
voltage and 0.13 s/60° at its higher voltage [4]. The allocation takes the slower figure:

$$R_{act} = \frac{\pi/3}{0.17} = 6.16\ \text{rad/s}$$

This assumes a 1:1 linkage and is a **no-load** rating; the servo is slower under
aerodynamic hinge moment, which this project does not model (limitation).

**Command limit.** If the FSW changes the command by Δ every frame (zero-order hold,
frame T), a first-order actuator with time constant τ settles into a pattern whose
peak slew rate, just after each command change, is

$$\dot\delta_{peak} = \frac{\Delta}{\tau\,(1 - e^{-T/\tau})}$$

This is largest at the fast end of the τ allocation, τ = 0.008176 s, where
τ(1 − e^(−T/τ)) = 0.0057697 s. Requiring δ̇_peak ≤ R_act:

$$\Delta \le 6.16 \times 0.0057697 = 0.035541\ \text{rad} \;\Rightarrow\; \Delta = 0.03554\ \text{rad}$$

(rounded down). At the slow end, τ = 0.016352 s, the peak is 4.75 rad/s. With this limit
the actuator never reaches its slew limit, so its position stays close to the
expected-position model: AN_002 finds a largest healthy mismatch of 0.0137 rad (was
0.0491 rad without the limit and with an unlimited actuator).

**Cost.** Full travel (±45°) takes 0.44 s; the 0.33 rad kick of a 5° step is spread over
about 9 frames. Small-signal behaviour (and the control-design margins) is unchanged,
because small corrections never reach the limit. Stuck-elevator detection slows from
0.04 s to 0.07 s (AN_003), because the command moves away from a jammed elevator more
slowly; the budget is > 30 s.

---

## 3. References

1. MIL-DTL-9490E, *Flight Control Systems — Design, Installation and Test of Piloted
   Aircraft, General Specification For*, §3.1.2.1 "Attitude hold (pitch and roll)".
   Read via the eMilSpec mirror:
   <https://aircraftandairframestructuralcompone.emilspec.com/MIL-DTL-9490/page10.html>.
   This is the successor to MIL-F-9490D; the D text itself was not available to the
   project.
2. `byu-magicc/mavsim_public`, commit `10363e0eaeb16a61a7463505f8e122a9eb7e2b4e`:
   `parameters/aerosonde_parameters.py`, `parameters/sensor_parameters.py`,
   `controllers/autopilot.py`.
3. InvenSense, *MPU-6000 and MPU-6050 Product Specification*, PS-MPU-6000A-00,
   Revision 3.1, 24 Oct 2011, §6.1 Gyroscope Specifications.
4. Hitec RCD, *HS-5087MH HV Premium Digital Metal Gear Micro Servo*, product
   specification: speed 0.17 ~ 0.13 s/60°.
   <https://hitecrcd.com/hs-5087mh-hv-premium-digital-metal-gear-micro-servo>. Same
   figures on the Horizon Hobby listing (0.17 s/60° at 4.8 V, 0.13 s/60° at 6.0 V):
   <https://horizonhobby.com/product/hs-5087mh-micro-digital-hv-metal-gear-servo/HRC35087S.html>.
