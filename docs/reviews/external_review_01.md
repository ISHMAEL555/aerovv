# External review 01 — dispositions

| Item | Value |
|---|---|
| Source | [external_review_01_source.md](external_review_01_source.md), verbatim as received (commit `05d2f79`) |
| Findings | 25. Tracked as ER1-01..ER1-25 so they do not collide with change requests (CR-nnn); the reviewer's own number is kept in its own column |
| Assessment | Each finding checked against the repo by Claude, with file/line evidence and a recommended disposition (2026-12-10) |
| Dispositions | Decided by Ishmael, 2026-12-10: all as recommended |
| Status | Closed 2026-12-14. Each row closes when the work it becomes is merged and re-verified; see §4 |

## 1. Register

Disposition: **A** = Accept, **PA** = Partially accept, **R** = Reject.

| ER1 | Reviewer ID | Finding (short) | Disposition | Rationale | Becomes |
|---|---|---|---|---|---|
| ER1-01 | CR-01 | Safe mode is not inherently a safe state | A | Trim elevator is right only for the trim condition; SYS-007 rationale and FHA HAZ-08 claim the aircraft "stays near" trimmed flight, and report finding 9 already shows a drift from a climb | CR-004 (a) |
| ER1-02 | CR-02 | Reassess classifications that rely on sparsely populated areas | PA | Reliance is already explicit and flagged (FHA §2, ASM-13). Keep the classification; add a written sensitivity: what changes (Catastrophic, DAL A, affected SYS) if ASM-13 is removed | FHA rev. 2 §4a (§3; done); no requirement change |
| ER1-03 | CR-03 | Counter inequality is the only freshness check | PA | Accurate: any counter change is accepted, so backward jumps or replays pass. Add an interface contract and a progression check (counter must advance by exactly 1). Sample age stays N/A while synchronous sampling (ASM-12) holds | CR-005 (b) |
| ER1-04 | CR-04 | Actuator monitor detection coverage and false-alarm performance | A | False alarms only shown in nominal runs at the two τ ends; detection only for a jam at its current position; the undetectable band (jam within 0.10 rad of expected) is named but not measured | CR-007 (d) for the false-alarm check over all nominal runs and the fault-class scenarios; CR-008 for detection coverage and latency (with ER1-13) |
| ER1-05 | CR-05 | Remove claims that fixed trim guarantees safety | PA | No "guarantee" wording exists; the two benign-trim claims under ER1-01 are the same issue | CR-004 (a) |
| ER1-06 | CR-06 | Validate beyond 25 m/s | PA | Declare the envelope as the single trim point and record it as a limitation. Multi-point validation needs new trim derivations per speed: out of scope | CONOPS rev. 7 §6a (§3; done) |
| ER1-07 | CR-07 | Parameter sweeps | PA | Sweep actuator τ and sensor latency with the existing analysis harness. Airspeed, density and CG sweeps depend on ER1-06 and are deferred | [sweep_study.md](sweep_study.md) (§3; done; slew rate added) |
| ER1-08 | CR-08 | Actuator rate limit and saturation recovery | A | No rate limit is modelled (ASM-12). The rate value must be sourced or allocated (rule 3) before F6 is re-run. Doing so found design defect PR-001 (false elevator fault with a servo-speed actuator) | CR-006 (c), fixing PR-001 |
| ER1-09 | CR-09 | Attitude-sensor noise, bias, drift, latency | PA | Drift exists (F7). Add constant bias and latency as scenario parameters. Noise stays zero until a sourced value exists (rule 3) | TP-017 (§3; done with ER1-20) |
| ER1-10 | CR-10 | Overshoot, peak pitch rate, control effort, saturation time | A | Saturation time is already measured (TP-007); add the other metrics to the closed-loop reports | TP-001/TP-007 recorded metrics (§3; done) |
| ER1-11 | CR-11 | Attitude/rate consistency residual | PA | Most valuable finding: could detect F7 drift (R-01) and gyro bias (R-02), but cannot isolate which sensor failed. Accepted as an analysis study; a monitor would be a later CR | [consistency_study.md](consistency_study.md) (§3; done) |
| ER1-12 | CR-12 | Isolate actuator from position-feedback failure | R | Already addressed: FMEA FM-09 records that the monitor cannot tell which side failed and takes the conservative response. Isolation needs a second position sensor or a plant model: a design change, not a correction | — |
| ER1-13 | CR-13 | SYS-006: fault classes, detection latency, false-alarm criteria | A | Threshold, persistence and a no-false-alarm acceptance exist; fault classes are not named and latency is stated only for F5. Latency to be stated from the time the miscompare first exceeds the threshold | CR-008 |
| ER1-14 | CR-14 | SYS-007: define fallback behaviour and envelope | A | Also fixes a dangling reference in its acceptance ("tolerance set in Phase 2", never set) | CR-004 (a) |
| ER1-15 | CR-15 | SYS-002/005 timing, freshness, startup semantics | PA | Timing and confirmation are already explicit (2 frames, within 0.01 s). Freshness wording follows ER1-03; startup is defined only at HLR level (HLR-003, HLR-008) | CR-005 (b) |
| ER1-16 | CR-16 | Update affected derived requirements | A | Handled inside each CR's impact analysis | CR-004 (a), CR-005 (b) |
| ER1-17 | CR-17 | LLRs: counter rollover, discontinuity, sample age | PA | Rollover is already defined and tested (LLR-004). Add discontinuity handling; state sample age as N/A with its justification | CR-005 (b) |
| ER1-18 | CR-18 | Fault-mode-to-verification coverage | A | FMEA §3 maps scenarios to failure modes by hand; the trace tool does not check it. Generate an FM → scenario → test → result matrix | Trace tool check C9 and `build/trace/fault_mode_matrix.md` (§3; done) |
| ER1-19 | CR-19 | Stuck at arbitrary position, runaway, feedback faults | A | The only actuator fault freezes the elevator at its current position | CR-007 (d) |
| ER1-20 | CR-20 | Gyro bias, scale factor, live-counter freeze, attitude drift | A | Drift exists (TP-008); the rest are documented as undetectable (R-02, R-03) but their effect is not measured. Add "not detected" scenarios that quantify them | TP-016 (§3; done) |
| ER1-21 | CR-21 | Simultaneous faults and mode priority | A | Priority is unit-tested (TC_024) but not closed-loop | CR-007 (d) |
| ER1-22 | CR-22 | Fallback entry from high pitch rate and off-trim | A | TP-005 enters from a 5° climb attitude; high pitch rate is not tested | CR-007 (d) |
| ER1-23 | CR-23 | Monte Carlo uncertainty analysis | R | Out of scope for this project; the targeted sweeps of ER1-07 cover the main uncertainties | — |
| ER1-24 | CR-24 | Reproducible artifacts supporting coverage claims | PA | Each CI run uploads the evidence, but it expires after the default 90 days and there is no release. Tag a release with the evidence attached | Release `v1.0.2` with the CI evidence attached (§4) |
| ER1-25 | CR-25 | Distinguish demonstration coverage from DO-178C compliance | R | Already addressed: README and report disclaimer, PSAC "does not claim compliance", MC/DC documented as "a local demonstration and not a CI gate" | — |

## 2. Implementation order

Agreed order for the requirement-changing work, one commit each, stopping for review
after each:

1. **CR-004 (a):** rename Safe mode to Fallback mode and remove safe-state wording.
2. **CR-005 (b):** freshness interface contract and progression check, plus tests.
3. **CR-006 (c):** actuator rate limit in the sim, F6 re-run. Blocked until the rate
   value is sourced or allocated.
4. **CR-007 (d):** new scenarios (arbitrary-position jam, runaway, feedback fault,
   simultaneous faults, fallback entry from off-trim and high pitch rate) and a
   false-alarm check over all nominal runs.

The remaining accepted items (ER1-02, 04 detection part, 06, 07, 09, 10, 11, 13, 18,
20, 24) are planned after (d); their order is still to be agreed.

## 3. Work outside change control

Items that change tools or evidence but no requirement. They follow the same rule:
predictions are written before the change and checked after it.

### ER1-18 — Fault-mode coverage matrix (trace tool check C9)

**Change.** `tools/trace_matrix.py` reads the FMEA failure modes (`| FM-nn |` rows), the
residual risks that name them (§2 rows), and a new docstring tag in closed-loop tests,
`FailureModes: FM-nn`. It writes `build/trace/fault_mode_matrix.md` and adds check
**C9**: every failure mode has a passing tagged test, or is named by a residual risk,
or its equipment is outside the system boundary; every tag names an existing failure
mode. CI fails on a C9 gap, like C1–C8. New self-tests plant a C9 gap.

**Predictions** (before the change):

| Item | Prediction |
|---|---|
| Tested | FM-01, FM-02a, FM-03, FM-05, FM-07, FM-08, FM-09; FM-06 by TP-008 (as "not detected") |
| Residual risk only, no test | FM-02b (R-03), FM-04 (R-02); these are the ER1-20 scenarios still to come |
| Both tested and residual risk | FM-06 (R-01), FM-07 and FM-08 (R-04) |
| Outside the boundary | FM-10 (GCS link) |
| C9 gaps | 0; trace still 68/68 |
| Self-tests | TQ_001..007 pass; new TQ_008 (failure mode with its only tag removed) and TQ_009 (tag naming an unknown failure mode) both report C9 and exit 1 |

**Results** (clean `./tools/reproduce.sh`, exit 0):

| Item | Predicted | Result |
|---|---|---|
| Fault-mode matrix | as listed above | **Exactly as predicted:** 8 tested (FM-01, 02a, 03, 05, 06, 07, 08, 09), of which FM-06, 07 and 08 also carry a residual risk; FM-02b (R-03) and FM-04 (R-02) residual risk only; FM-10 outside the boundary |
| C9 gaps | 0 | 0; trace 68/68; 11/11 failure modes dispositioned |
| Self-tests | 9/9 | 9/9. TQ_008 reports `C9 FM-02a has no passing test, no residual risk and is inside the boundary`; TQ_009 reports the unknown tag FM-99 |
| CI | — | The matrix is in the uploaded `build/trace/` evidence and in the run summary |

Limit of the check: C9 accepts a residual risk as a disposition, so FM-02b and FM-04
pass without any test of their effect. ER1-20 (scenarios that measure those effects)
is still open.


### ER1-20 and ER1-09 — Gyro and attitude sensor-error scenarios

**Change.** Verification only; no requirement or flight-software change. Simulator
fault types `q_bias` (adds `value` rad/s), `q_scale` (multiplies by `value`),
`q_stuck_live` (value frozen at onset, sequence counter still counting), `theta_bias`
(adds `value` rad), and a scenario option `sensor_delay_frames` (both sensors delivered
N frames late, counters intact). New procedures TP-016 (gyro errors) and TP-017
(attitude bias, sensor latency).

**Fault sizes.** The MPU-6000 datasheet's zero-rate and scale-factor tolerances could not
be retrieved (one copy behind a login, the manufacturer's copy returned HTTP 503), so no
datasheet value is used. The sizes are **test stimuli**, chosen so that no unverified
number is needed:
- gyro bias **1 °/s**, with results reported per °/s, because the response is linear in
  the bias;
- scale factor **−1** (polarity reversed), a wiring or installation failure that needs
  no number;
- stuck value with a live counter, frozen at whatever the gyro read at onset (during a
  hold, and at the transient peak of a 5° step);
- attitude bias **5°**, the same end state as F7 (TP-008), for comparison;
- latency of **1 and 2 frames** (10 and 20 ms), as probes.

**Predictions** (before the change):

| Scenario | Prediction |
|---|---|
| Gyro bias 1 °/s in hold (FM-04) | Not detected (in range, valid, fresh). The Normal-law integrator cancels the constant Kq·b = 0.0039 rad command offset, so the steady attitude error returns to about 0 and peak error stays well under 0.5°. **This would contradict FMEA FM-04's "small attitude offset in Normal mode"** |
| Gyro polarity reversed in hold, then a 5° step (FM-04) | Not detected while q stays in range. Rate damping becomes rate anti-damping: lightly damped (ζ roughly 0.15–0.2) or unstable. If q grows past full scale (4.36 rad/s), samples are rejected and the PCF goes **Degraded**, which uses no gyro, so it could recover. Uncertain which happens |
| Gyro stuck, live counter, during hold (FM-02b) | Not detected. Equivalent to losing rate damping with the Normal gains: oscillatory, possibly unstable. Uncertain |
| Gyro stuck at the transient peak of a 5° step (about 22 °/s, FM-02b) | Not detected. Acts as a 22 °/s bias: an attitude excursion of a few degrees while the integrator absorbs Kq·q ≈ 0.085 rad, then a return to the reference |
| Attitude bias 5° in hold (FM-06 class) | Not detected. The aircraft is held 5° off; the display shows the biased value as valid (as F7) |
| Latency 1 and 2 frames, nominal steps | SYS-001 still met; overshoot grows (about 8° of phase lost per frame at the 14.5 rad/s crossover); no false alarm |
| Fault-mode matrix | FM-02b and FM-04 move from "residual risk only" to "tested + residual risk"; still 0 gaps |

**Results** (clean `./tools/reproduce.sh`, exit 0; 96/96 closed loop):

| Scenario | Predicted | Result |
|---|---|---|
| Gyro bias 1 °/s | absorbed; steady error about 0; FMEA FM-04 wrong | **As predicted:** peak 0.048°, last 5 s 0.004° per °/s. FMEA FM-04 corrected (rev. 6) |
| Polarity reversed | lightly damped or unstable; maybe rescued by Degraded if q exceeds full scale | **Worse than predicted, and the rescue did not happen:** a sustained oscillation of ±15.7° in attitude and up to 112 °/s in q, below the 250 °/s full scale, so never rejected and never annunciated |
| Stuck during hold | oscillatory, possibly unstable | **Prediction wrong:** stable; step overshoot 1.44° (nominal 0.71°), settling 1.66 s |
| Stuck at 22 °/s | a few degrees of excursion | **Prediction wrong (milder):** overshoot 0.48°, settling 0.62 s; the integrator absorbs it like a bias |
| Attitude bias 5° | held 5° off, display valid | **As predicted:** −5.00° |
| Latency 1 and 2 frames | SYS-001 met; more overshoot | **As predicted:** overshoot +0.02° / +0.05° (up), +0.04° / +0.18° (down); settling unchanged |
| Fault-mode matrix | FM-02b, FM-04 tested + residual risk | **As predicted;** 11/11 dispositioned, 0 gaps |

**Implementation slip, caught before any test ran:** the first version of the latency
pipe re-sent the first sample while it filled, which repeats the sequence counter. The
PCF would have rejected it as stale at start-up, correctly. Fixed by starting the
sensors before t = 0.

**What it changes:** the worst undetected sensor failure is now a reversed gyro
polarity, not a bias. That makes the attitude/rate consistency check (ER1-11) the most
valuable remaining item.


### ER1-11 — Attitude/rate consistency study (analysis only)

**Method.** Wings level (ASM-05), pitch-attitude kinematics give θ̇ = q exactly. Over a
window of W seconds the residual

  r(k) = [θ_meas(k) − θ_meas(k − W/T)] − T · Σ trapezoid(q_meas over the same window)

is zero for perfect sensors, apart from gyro noise and integration error. The study
evaluates r **offline** on the closed-loop logs: valid up to the moment of detection,
because the flight software runs unchanged until then. For each window W ∈ {0.5, 1, 2,
5} s, the threshold uses AN_002's rule: 2 × the largest healthy |r| over every
fault-free frame of all 32 scenarios. Detection: first time after onset that |r|
exceeds the threshold. No flight-software or requirement change; a monitor would be a
later CR.

**Predictions** (before the script exists):

| Item | Prediction |
|---|---|
| Healthy residual | Dominated by integrated gyro noise, σ·√(W·T): 0.013° at W = 1 s with σ = 0.13 °/s; integration error during steps is negligible (≈ T³/12·q̈ per frame). Threshold at W = 1 s about 0.1° |
| Caveat | The sim's attitude sensor is noise-free (no sourced value), so every threshold here is optimistic. A real attitude-sensor noise adds directly to r |
| Gyro bias 1 °/s (TP-016a) | Detected about 0.1 s after onset at W = 1 s; minimum detectable bias about threshold / W ≈ 0.1 °/s |
| Polarity reversed (TP-016b) | r = −2∫q: detected within about 1 s, as the oscillation starts to grow |
| Gyro stuck in hold (TP-016c) | **Not detected while the aircraft holds attitude** (a frozen near-zero rate looks right); detected at the 10 s step |
| Gyro stuck at 22 °/s (TP-016d) | Detected within 1–2 frames |
| Attitude bias 5° (TP-017a) | Detected the next frame (a 5° jump with no rate); then invisible once the window has passed |
| Attitude drift 0.083 °/s (F7, TP-008) | Not detected at W ≤ 1 s; detected for W of about 2–5 s, within about W seconds |
| Isolation | None: the residual says gyro and attitude disagree, not which one failed. Which mode to enter (Degraded if the gyro is wrong, Fallback if the attitude is) cannot be decided from r alone |

**Results** (`tools/consistency_study.py`; full record in [consistency_study.md](consistency_study.md)):

| Item | Predicted | Result |
|---|---|---|
| Threshold, W = 1 s | about 0.1° | **As predicted:** 0.084° (healthy max 0.042°) |
| Gyro bias 1 °/s | about 0.1 s; smallest bias about 0.1 °/s | **As predicted:** 0.10 s; 0.084 °/s |
| Polarity reversed | within about 1 s | **Prediction wrong:** 2.7–2.9 s at every window, the time the oscillation needs to grow from noise |
| Gyro stuck in hold | not detected until the step | **Prediction wrong:** 0.28–0.43 s, because the value froze at 0.20 °/s, above threshold / W. A freeze below about 0.06–0.08 °/s (roughly half of all cases) would stay unseen until a manoeuvre |
| Gyro stuck at 22 °/s | 1–2 frames | **As predicted:** 0.03 s (n/a at W = 5 s, where the fault starts before the first full window) |
| Attitude bias 5° | next frame | **As predicted:** 0.00 s |
| F7 drift | not at W ≤ 1 s; at W = 2–5 s within about W | **As predicted:** 1.31 s (W = 2), 1.94 s (W = 5). At W = 0.5 and 1 s the signal is at or below the threshold; the listed times are noise and are marked unreliable |
| Isolation | none | **As predicted.** Without isolation only Fallback is a safe reaction (Degraded would fly on a failed attitude sensor) |

**Slip caught in review of the first output:** the W = 5 s cell for the fault at 2.10 s
first showed 2.90 s, an artefact of the window not being full until 5 s. The script now
reports n/a for such cells.


### ER1-02 — FHA sensitivity to ASM-13

**Change.** FHA rev. 2 gains §4a, "Sensitivity to ASM-13". The classification is kept
(disposition PA); the section states what changes if the operational limitation is
removed. It uses only what the FHA already sources: ref. [2] Table 1 objectives,
ARP4754B DAL mapping, and the hazard table's world effects.

**Expected outcome** (before writing):

| Item | Expected |
|---|---|
| Hazards that change | HAZ-01..HAZ-06 (each cites ground impact under ASM-13) → Catastrophic. HAZ-07, HAZ-08 stay Major (no world effect cited) |
| FDAL / IDAL | B → **A** for FN-01 and FN-02; the single unpartitioned software item → Level A-style |
| Objective | Extremely Remote → Extremely Improbable, **and not from a single failure** |
| Architecture | Fails that objective: R-01, R-02 (reversed polarity), R-03 and R-04 are each a single failure that leads to a Catastrophic condition without detection or recovery. Redundancy would be required, not just more rigour |
| Software | MC/DC becomes a required objective (today a local demonstration; CI's GCC 13 cannot measure it) |

**Result:** FHA rev. 2 §4a written; the outcome matched the expectation on every row. One
addition: a redundant architecture could argue independence and recover part of the
DAL reduction that FHA §4 rationale 2 cannot take today. No requirement change; the
classifications stay as they are while ASM-13 holds.

### ER1-06 — Declared envelope

**Change.** CONOPS rev. 7 §6a lists what the evidence covers (one design point;
references ±5° plus the 30° F6 step; actuator τ across its allocation and slew at its
slowest allocated rate; sensor latency 0–20 ms; the 32 fault scenarios; runs up to 65 s)
and what it does not (other speeds, altitudes, mass and CG; bank; gusts; phugoid and
long-term behaviour; other flight phases; attitude noise and servo load; hardware). The
report's §10 points to it. Documentation only; no prediction to test.


### ER1-07 — Sweeps: actuator time constant, actuator slew rate, sensor latency

**Method.** `tools/sweep_study.py` runs the closed-loop simulator (unmodified flight
software) on TP-011's profile: +5° at 2 s, −5° at 10 s, +30° at 18 s (saturating), back
to trim at 28 s. It varies one parameter at a time, with the others nominal:
- actuator τ from 0.002 to 0.06 s (allocation 0.008176–0.016352 s);
- actuator slew rate from 2 to 6.16 rad/s (allocation ≥ 6.16 rad/s);
- sensor latency from 0 to 10 frames (0–100 ms).

Per point it records:
- **SYS-016:** any mode change in this healthy run is a false alarm;
- **SYS-001:** |θ_ref − θ| ≤ 0.5° from 5 s after each ±5° step until the next step;
- the overshoot of the first step.

The result is the first grid point where each requirement breaks, at the resolution of
the grid. Analysis only.

**Predictions** (before the tool exists):

| Sweep | Prediction |
|---|---|
| τ above the allocation | False elevator fault first, once the actuator lags the model (τ_m = 0.012264 s) by more than 0.10 rad during a rate-limited ramp: 3.554 rad/s × (τ − τ_m) > 0.10, so **τ ≈ 0.04 s** (about 2.4× the allocation's upper end) |
| τ below the allocation | No false alarm at any τ: the lag difference is at most 3.554 × τ_m = 0.044 rad < 0.10 |
| Slew rate below 6.16 rad/s | False alarm once the actuator cannot keep up with the 3.554 rad/s command ramp: **at about 3.5 rad/s**, a margin of about 1.7× below the allocation |
| Latency | No false alarm (the monitor does not use the delayed sensors). SYS-001 breaks as the delay eats the 59.5° phase margin at the 14.5 rad/s crossover: all of it at about 0.072 s ≈ 7 frames, so **SYS-001 fails at about 5–7 frames** |

**Results** (`tools/sweep_study.py`; record in [sweep_study.md](sweep_study.md)):

| Sweep | Predicted | Result |
|---|---|---|
| τ above the allocation | false alarm at τ ≈ 0.04 s | **As predicted:** passes at 0.040 s, false alarm at 0.045 s (2.4× the allocation's upper end) |
| τ below the allocation | never a false alarm | **As predicted:** none down to 0.002 s |
| Slew rate | false alarm at about 3.5 rad/s | **Slightly better than predicted:** passes at 3.25, false alarm at 3.0 rad/s (1.9× margin below 6.16) |
| Latency | no false alarm; SYS-001 fails at about 5–7 frames | **As predicted, at the upper end:** passes at 60 ms, fails at 70 ms; no false alarm at any delay |

Where SYS-001 fails together with a false alarm, the false Fallback is the cause, not a
degraded loop. Latency is the narrowest margin found.


### ER1-10 — Performance metrics beyond tracking error

**Change.** TP-001 (nominal ±5° steps) and TP-007 (30° saturating step) additionally
record, per step: overshoot and settling time (to within 0.5°), peak |q|, and control
effort as peak and RMS |δe_cmd − δe_trim|. Recorded only; pass criteria unchanged. They
appear in the report's generated closed-loop table.

**Predictions** (from earlier runs, before the change):

| Metric | TP-001 | TP-007 |
|---|---|---|
| Overshoot | about 0.7° (+5° step), 1.6° (−5° step, a 10° change) | larger, because of saturation; anti-windup keeps it moderate |
| Settling to 0.5° | about 1.6 s and 2.1 s | longer than TP-001 |
| Peak \|q\| | about 60 °/s | higher than TP-001 |
| Peak \|δe_cmd − trim\| | well below the 0.92 rad available to the stop | 0.65 rad (the command saturates at −45°, 0.651 rad from trim) |

**Results:** every prediction held. TP-001: overshoot 0.71° / 1.57°, settling 1.61 / 2.14 s,
peak |q| 31 / 59 °/s, peak effort 0.29 / 0.50 rad. TP-007: overshoot 2.47° / 2.63°,
settling 2.80 / 2.74 s, peak |q| 89 / 110 °/s, peak effort 0.651 rad on the 30° step.
Not predicted: the return step also saturates, at the opposite stop (0.92 rad from trim).



## 4. Closure

Every accepted or partially accepted row is merged on `main` and re-verified from a
clean `./tools/reproduce.sh` (results recorded in the CR or in §3). Closed 2026-12-14.

| ER1 | Closed by | Re-verification record |
|---|---|---|
| 01, 05, 14 | CR-004 `73bb800` | change_log CR-004 |
| 16 | CR-004 `73bb800`, CR-005 `dd1b2f1` | change_log CR-004, CR-005 |
| 02 | FHA rev. 2 §4a `512d49d` | §3 ER1-02 |
| 03, 15, 17 | CR-005 `dd1b2f1` | change_log CR-005 (with CR-006) |
| 04 | CR-007 `e6b9393` (false alarms), CR-008 `e7a762e` (detection) | change_log CR-007, CR-008 |
| 06 | CONOPS rev. 7 §6a `3ee2a06` | §3 ER1-06 (documentation only) |
| 07 | `23e49f2` | §3 ER1-07, [sweep_study.md](sweep_study.md) |
| 08 | CR-006 `bc8191d`, fixing PR-001 (GitHub issue #1, closed) | change_log CR-006 |
| 09, 20 | TP-016, TP-017 `7f24f28` | §3 ER1-20 and ER1-09 |
| 10 | `e5d8f60` | §3 ER1-10 |
| 11 | `c76e1cf` | §3 ER1-11, [consistency_study.md](consistency_study.md) |
| 13 | CR-008 `e7a762e` | change_log CR-008 |
| 18 | Trace check C9 `1a3d40b` | §3 ER1-18 |
| 19, 21, 22 | CR-007 `e6b9393` | change_log CR-007 |
| 24 | GitHub release `v1.0.2`: the tagged commit's CI evidence (`verification-evidence` artifact) attached as a release asset, so it does not expire with the 90-day artifact retention. First closed by `v1.0.0`; v1.0.0 and v1.0.1 were deleted on 2026-12-14 after `CLAUDE.md` left the repository, and v1.0.2 replaces them | Release page |
| 12, 23, 25 | Rejected; no work | §1 rationale |

Closure means merged and re-verified. It does not mean reviewed: the changes were
self-reviewed by Claude, and the requirements they touched stay `status: draft` until
Ishmael reviews them.
