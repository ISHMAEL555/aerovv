# Failure Modes and Effects Analysis (FMEA): boundary equipment

| Item | Value |
|---|---|
| Document | FMEA (short) |
| Phase | 1 |
| Status | Rev. 6 — FM-02b/FM-04 effects measured, FM-04 effect corrected (ER1-20). Rev. 5 — residual risk R-04 and TP-012/013 coverage (CR-007). Rev. 4 — counter progression check (CR-005). Rev. 3 — Safe mode renamed Fallback (CR-004); rev. 2 expected-position monitor (CR-003). Self-reviewed by Claude, Ishmael review pending |
| Scope | Equipment at the PCF boundary ([CONOPS](../conops.md) §2): pitch-rate gyro, attitude sensor, elevator actuator, elevator position feedback, GCS link |

The [FHA](FHA.md) works **top-down**, from functions to failure conditions. This FMEA
works **bottom-up**: take each piece of equipment, ask how it can fail, and follow the
effect up to a failure condition (HAZ-nn). Where the two analyses meet, they show:
- which failures the PCF must **detect** (these become system requirements);
- which failures it **cannot** detect (these become recorded residual risks).

**Software is not in this FMEA.** Software does not wear out or fail randomly. Its
failures come from errors in requirements, design or code, and the development
assurance process at the assigned DAL ([FHA](FHA.md) §4) is what addresses them.

**No failure rates.** As in the FHA, no probabilities are assigned (decision D3).

---

## 1. Worksheet

"Effect if undetected" is what happens if the PCF does nothing. "PCF detection" is the
monitoring the system requirements will demand. Fault IDs F1–F7 are the closed-loop
scenarios in [standards.md](../plans/standards.md).

| ID | Equipment | Failure mode | Local effect | Effect if undetected | HAZ | PCF detection | Mitigation (mode) | Fault scenario |
|---|---|---|---|---|---|---|---|---|
| FM-01 | Pitch-rate gyro | Dropout: validity flag false | No usable pitch rate | Rate damping acts on missing data | HAZ-02 | Validity flag check | Degraded | F1 |
| FM-02a | Pitch-rate gyro | No new samples (sequence counter frozen) | Rate stuck at last value | Rate damping acts on a constant; oscillation possible | HAZ-02 | Sequence-counter freshness check (counter must advance by exactly 1, CR-005) | Degraded | F2 |
| FM-02b | Pitch-rate gyro | Value stuck while the sequence counter keeps incrementing | Rate stuck but looks fresh | Loss of rate damping (rev. 6, measured in TP-016: stable; overshoot after a 5° step 1.4° against 0.7° nominal) | HAZ-02 | **Not detectable** with the counter mechanism (decision D2) | None. Residual risk R-03 (§2) | TP-016 |
| FM-03 | Pitch-rate gyro | Out-of-range, NaN or ±inf output | Rate unusable or corrupt | Corrupt value in the control law; possible elevator hardover | HAZ-02, HAZ-05 | Range and finiteness check, with persistence | Degraded | F3 |
| FM-04 | Pitch-rate gyro | In-range bias or scale error | Rate slightly wrong but plausible | Bias: absorbed by the Normal-law integrator, no steady attitude offset (rev. 6; TP-016: 0.05° peak, 0.004° steady per °/s; rev. 0 said "small attitude offset", which was wrong). Polarity reversed: **sustained pitch oscillation**, about ±15° and ±100 °/s, below the gyro full scale, so never rejected (TP-016) | HAZ-02 | **Not detectable** with a single gyro (ASM-10) | None. Residual risk R-02 (§2) | TP-016 |
| FM-05 | Attitude sensor | Validity false, out-of-range, NaN/inf, or stale | No usable pitch attitude | Attitude loop acts on bad data; misleading display | HAZ-03, HAZ-06 | Validity, range, finiteness and freshness checks | Fallback; pitch removed from display, failure flag shown | F4 |
| FM-06 | Attitude sensor | Slow drift (bias growing over time) | Attitude plausible but wrong | Aircraft held at a wrong attitude; display misleading | HAZ-03, HAZ-06 | **Not detectable** with a single sensor (ASM-10) | None. Residual risk R-01 (§2) | F7 |
| FM-07 | Elevator actuator | Jam (stuck at a position) | Elevator does not move | Loss of pitch control, crew unaware | HAZ-04, HAZ-01 | Position vs expected-position miscompare (CR-003). A jam is detected once the commands would have moved a healthy actuator more than 0.10 rad away from it | Fallback; fault annunciated. The elevator stays jammed (R-04) | F5; TP-012 (CR-007) |
| FM-08 | Elevator actuator | Runaway or hardover | Elevator moves without or against command | Large pitch excursion | HAZ-04, HAZ-05 | Position vs expected-position miscompare (same monitor as FM-07) | Fallback; fault annunciated. The runaway continues (R-04) | TP-012 runaway (CR-007) |
| FM-09 | Elevator position feedback | Erroneous or failed position signal | Position disagrees with the real elevator | Either a false miscompare (nuisance Fallback) or a masked real jam | HAZ-04, HAZ-01 | Miscompare detects the **disagreement** but cannot tell which side failed | Fallback (conservative) | — |
| FM-10 | GCS link (outside the boundary) | Link loss or frozen display data at the GCS | Display stops updating | Crew sees stale attitude and mode | HAZ-06, HAZ-08 | **Not detectable by the PCF.** The PCF only produces display data | Out of scope; link monitoring belongs to the GCS / link function | — |

**F6 (large command causing saturation) is not a failure.** It is an operating
condition: a big reference step or disturbance drives the elevator command to its
limit. It is covered by HAZ-05 (command limiting) and by a requirement **not** to
declare a fault on saturation alone. A healthy actuator at its limit must not trigger
Fallback mode.

---

## 2. Residual risks (failures the PCF cannot detect)

| ID | Failure | Why it cannot be detected | Consequence | Possible future mitigation |
|---|---|---|---|---|
| R-01 | Slow attitude-sensor drift (FM-06, fault F7) | Every sample is valid, in range and fresh. With one sensor there is nothing to compare against | HAZ-03 and HAZ-06 remain possible without annunciation | A second, dissimilar attitude source and a cross-comparison monitor; or comparing integrated pitch rate against attitude (catches drift only while the gyro is healthy). ER1-11 study: F7 seen in 1.3 s with a 2 s window, with optimistic thresholds (noise-free attitude sensor) and no isolation |
| R-03 | Gyro value stuck with a live sequence counter (FM-02b) | Freshness is judged by the counter, not the value (decision D2). A frozen-value check would need sensor-noise data and risks false alarms in calm air | Loss of rate damping, unannunciated. Measured (TP-016): stable, step overshoot doubles (1.4° against 0.7°) | A frozen-value check once noise data is available; or an attitude-rate consistency check (as R-02); ER1-11 study: seen in 0.4 s if the frozen value exceeds about 0.06 °/s, otherwise at the next manoeuvre |
| R-02 | Gyro bias or scale error (FM-04) | Plausible, in-range data | Measured (TP-016): a bias is absorbed by the integrator (no steady offset); **a polarity reversal gives an unannunciated sustained pitch oscillation of about ±15°**, the worst gyro case found | Redundant gyro; or an attitude-rate consistency check, which would see q opposing dθ/dt. ER1-11 study ([consistency_study.md](../reviews/consistency_study.md)): a 1 °/s bias seen in 0.1 s, a reversed polarity in 2.9 s, with a 2 s window |
| R-04 | Elevator jam away from trim or runaway (FM-07, FM-08): **detected but not recoverable by the PCF** | Detection works (TP-012: 0.05 s). But the Fallback command cannot move a jammed or runaway elevator, so detection only annunciates | Runaway to the stop: pitch −68° within 1 s of onset (TP-012); jam 0.20 rad off trim: −16° within 1 s. α stays below the 0.47 rad stall criterion, so the hazard is a dive, not a stall | Actuator-level mitigation outside the boundary: servo power cut-off, a clutch, or a redundant surface; remote-pilot procedure (CONOPS §1.3) |

R-01..R-03 are failures the PCF cannot detect; R-04 is one it detects but cannot
mitigate (added by CR-007, from the TP-012 results). These residual risks are **accepted and recorded**, not hidden. F7 is still simulated in
Phase 6 to show the effect, and the result is documented as "not detectable".

---

## 3. Coverage check

| Fault scenario | FMEA row(s) | Expected PCF response |
|---|---|---|
| F1 | FM-01 | Degraded |
| F2 | FM-02a | Degraded |
| F3 | FM-03 | Degraded |
| F4 | FM-05 | Fallback; display removes pitch and shows the flag |
| F5 | FM-07 (FM-08 shares the monitor) | Fallback |
| F6 | Operating condition (§1 note) | No fault; limits respected |
| F7 | FM-06 → R-01 | Not detectable; residual risk recorded |
| TP-012 jam at an arbitrary position, runaway (CR-007) | FM-07, FM-08 → R-04 | Fallback; elevator not recoverable |
| TP-012 feedback bias (CR-007) | FM-09 | Fallback (nuisance; source cannot be isolated) |
| TP-013 simultaneous faults (CR-007) | FM-01 + FM-05; FM-01 + FM-09 | Prioritised mode and source |

All seven scenarios, and the CR-007 additions, are traced. Since ER1-18 the trace tool
generates this mapping from test tags (`FailureModes:`) as `build/trace/fault_mode_matrix.md`
and fails CI if a failure mode has no passing test, no residual risk and is inside the
boundary (check C9); this table is kept as the readable summary. Every row with PCF detection maps to at least one
system requirement in `requirements/system.yaml`.

---

## 4. Review record

| Date | Reviewer | Result | Notes |
|---|---|---|---|
| 2026-12-10 | Ishmael | Approved | Phase 1 |
| 2026-12-10 | Claude (self-review) | Ishmael review pending | Rev. 1: FM-02a/b, R-03 (CR-001) |
| 2026-12-10 | Claude (self-review) | Ishmael review pending | Rev. 2: expected-position miscompare (CR-003) |
| 2026-12-10 | Claude (self-review) | Ishmael review pending | Rev. 3: Safe mode renamed Fallback (CR-004) |
| 2026-12-10 | Claude (self-review) | Ishmael review pending | Rev. 4: FM-02a detection, counter progression (CR-005) |
| 2026-12-10 | Claude (self-review) | Ishmael review pending | Rev. 5: R-04, jam/runaway detected but not recoverable; coverage of TP-012/013 (CR-007) |
| 2026-12-10 | Claude (self-review) | Ishmael review pending | Rev. 6: FM-02b and FM-04 effects measured (TP-016); FM-04 rev. 0 claim of a steady attitude offset corrected; polarity reversal added to R-02 (ER1-20) |
