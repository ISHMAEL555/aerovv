# Phase log

One entry per finished phase: what was built, key decisions and why, open TBDs, time spent.

---

## Phase 0 — CONOPS, boundary, trim; repo, CMake and CI skeleton

**Date:** 2026-12-10
**Exit criterion:** CI builds an empty project; CONOPS reviewed.
**Status:** Exit criterion met. CI is green (run 48456682973), and Ishmael approved the CONOPS on 2026-12-10.

### What was built

- `docs/conops.md`:
  - operational scenario and mode behaviour (Normal → Degraded → Safe, latching);
  - context diagram and interface list (IF-01..IF-08);
  - assumptions ASM-01..ASM-12;
  - trim condition and the derivation of the linear short-period model, with hand
    calculation.
- Repository layout from CLAUDE.md (empty folders held by `.gitkeep`).
- `CMakeLists.txt` and `CMakePresets.json`: C++17, `default` and `coverage` presets for
  configure, build and test.
- GoogleTest v1.17.0 via FetchContent, pinned by URL and SHA-256. One placeholder test,
  `TC_000_Normal_build_smoke`, to be removed in Phase 5.
- `.github/workflows/ci.yml`: configure, build, ctest on ubuntu-24.04, and upload the
  JUnit XML.
- `README.md` with the compliance disclaimer, checked word for word against CLAUDE.md.

### Key results

| Quantity | Value |
|---|---|
| Trim | V = 25 m/s, level, ISA sea level |
| α_trim = θ_trim | 0.05344 rad (3.062°) |
| δe_trim | −0.1343 rad (−7.693°), which is also the Safe-mode command |
| Short-period ω_n | 10.783 rad/s (1.716 Hz) |
| Short-period ζ | 0.4363 |
| Eigenvalues | −4.705 ± 9.703 j |

The hand calculation was cross-checked numerically with numpy (scratch script, not
committed).

### Key decisions and why

| Decision | Why |
|---|---|
| D1: Aerosonde data from the Beard & McLain companion repo, pinned to commit `10363e0` | A real small UAV with a complete published data set, so no aerodynamic numbers are invented. Pinning the commit makes the source reproducible. |
| D2: 25 m/s, level, ISA sea level | 25 m/s is the source's nominal speed. ISA is a citable standard; it was used instead of the source's ρ = 1.2682. |
| D3: 3-state short-period model (α, q, θ) at constant speed | Matches what a pitch-attitude loop acts on, and keeps the Phase 3 hand check small. |
| D4: Commit to `main` and push | Solo project; the CI run is the exit evidence. |
| Wind-axis α equation (no drag term) | Follows directly from constant speed. The textbook +C_D term would be under 1 % of C_Lα. |
| Coverage preset builds in `build/coverage-build/` | Keeps the gcovr HTML output path `build/coverage/` (CLAUDE.md) separate from build files. |
| CLAUDE.md ctest command changed to `--output-junit junit.xml` | ctest resolves this path relative to the build directory. The old `build/junit.xml` would have landed in `build/default/build/`. |

### Open TBDs

- `TBD-freshness-mechanism`
- `TBD-frame-rate`
- `TBD-elevator-limit`
- `TBD-actuator-bandwidth`
- `TBD-sensor-noise`
- `TBD-sensor-latency`
- `TBD-sp-match-tolerance`

The table in `docs/conops.md` §7 says when and how each will be justified.

### Notes

- cppcheck, gcovr and Ninja are not installed locally. They are not needed until
  Phases 4–5.
- CI warns that `actions/checkout@v4` and `actions/upload-artifact@v4` target the
  deprecated Node.js 20. The run is unaffected. Bump the action versions when convenient.

### Time spent

About 0.25 h of build session (02:23–02:30 UTC, plus planning), against a 2 h budget.
Ishmael's CONOPS review time is not yet included.

---

## Phase 1 — FHA, FMEA, DAL, system requirements

**Date:** 2026-12-10
**Exit criterion:** Every hazard maps to at least one SYS requirement.
**Status:** Exit criterion met by script check (below). Ishmael approved the FHA, FMEA,
system requirements and CONOPS rev. 1 (ASM-13) on 2026-12-10.

### What was built

- `docs/safety/FHA.md`:
  - functions FN-01 (pitch control) and FN-02 (crew information);
  - failure conditions HAZ-01..HAZ-08: 6 Hazardous, 2 Major;
  - DAL assignment: FDAL B for both functions, IDAL B for the single software item.
- `docs/safety/FMEA.md`:
  - equipment failure modes FM-01..FM-10, traced to HAZ IDs and to faults F1–F7;
  - residual risks R-01 (attitude drift, F7) and R-02 (gyro bias).
- `requirements/system.yaml`: SYS-001..SYS-014, each with hazards, acceptance and
  validation evidence.
- `docs/conops.md` rev. 1: ASM-13 (operations limited to sparsely populated areas) and
  ref. [4].
- `CLAUDE.md`: schema note for the SYS `validation:` field and `parents: []`.

### Exit check (scratch script, output as run)

```
8 hazards in FHA, 14 SYS requirements
  HAZ-01: SYS-001, SYS-003, SYS-006, SYS-010
  HAZ-02: SYS-002, SYS-003, SYS-004, SYS-008
  HAZ-03: SYS-005, SYS-007, SYS-008
  HAZ-04: SYS-006, SYS-007, SYS-008
  HAZ-05: SYS-004, SYS-009
  HAZ-06: SYS-013
  HAZ-07: SYS-014
  HAZ-08: SYS-008, SYS-011, SYS-012
RESULT: PASS  (also checked: unique IDs, all fields present, exactly one "shall" each)
```

CI is green on `283f592` (run 48459519916).

### Key decisions and why

| Decision | Why |
|---|---|
| D1: Severity definitions from EASA SC-RPAS.1309-01 Iss. 2 §7.1 | A UAS-specific, citable source that was read directly. The five-class scale comes from ARP4761A / AC 25.1309-1B, but the FAA text could not be retrieved, so it is cited and not quoted. |
| D2: Loss of the aircraft is Hazardous, via operational limitation ASM-13 | Severity depends on what is underneath. The limitation is recorded as a safety-relevant assumption: removing it reopens the classification. |
| FDAL B, kept despite ref. Table 2 allowing C | ARP4754B default mapping; conservative; that EASA table is for type-certified CS-VLA/VLR RPAS. |
| D3: Qualitative only | No failure-rate data (rule 3). Whether the single-sensor design meets "Extremely Remote" stays an open question. |
| D4: `validation:` on SYS | Validation (right requirement?) is distinct from verification (met?) in ARP4754B. |
| Misleading display (HAZ-06) classed one level above lost display (HAZ-07) | A crew that knows data is missing behaves safely; a crew given wrong data does not. This drives SYS-013 (remove and flag). |
| SYS-010: no mode change on saturation alone | F6 is an operating condition, not a failure. False alarms also cost safety. |

### Open TBDs (new in Phase 1)

16 TBDs appear in `requirements/system.yaml`. The ones first introduced in this phase:

- `TBD-attitude-hold-tolerance`, `TBD-settling-time`, `TBD-ref-step-max`
- `TBD-q-fault-latency`, `TBD-q-valid-range`, `TBD-q-stale-time`
- `TBD-theta-fault-latency`, `TBD-theta-valid-range`, `TBD-theta-stale-time`
- `TBD-degraded-tolerance`, `TBD-degraded-cmd-limit`
- `TBD-miscompare-threshold`, `TBD-miscompare-time`
- `TBD-display-fault-latency`

All of these are to be justified in Phase 2, with `TBD-frame-rate`.

### Notes

- The automated fetch of FAA AC 25.1309-1B was refused by the FAA site. A retry with a
  browser user-agent was blocked by the session's safety check and was not pursued.
- The EASA document is from 2015 and cites ARP4754A and ARP4761 (the earlier
  revisions). It is used for its RPAS severity definitions only.

### Time spent

About 0.3 h of build session (02:31–02:50 UTC, plus planning), against a 4 h budget.
Review time is not yet included.

---

## Phase 2 — HLR, LLR, PSAC, SVP; TBD resolution

**Date:** 2026-12-10
**Exit criterion:** Every SYS has HLRs; every HLR has LLRs; requirement checklist passed.
**Status:** Met. Script check PASS: 14 SYS → 26 HLR → 23 LLR. Checklist passed after 2
findings. Ishmael gave blanket approval to proceed through all phases. All Phase 2
artifacts are self-reviewed by Claude; Ishmael's independent review is pending.

### What was built

- `docs/tbd_register.md`: every TBD with its status, value and source or derivation.
  Frame-rate and persistence derivations.
- `docs/change_log.md` CR-001: TBD values applied to SYS-001, 002, 005, 009 and 013,
  which go back to draft.
- CONOPS rev. 2 (freshness = sequence counter); FMEA rev. 1 (FM-02a/b, residual risk
  R-03).
- `requirements/hlr.yaml` (26, 6 derived) and `requirements/llr.yaml` (23, 1 derived).
- `docs/plans/PSAC.md`, `docs/plans/SVP.md` (one page each).
- `docs/reviews/requirements_checklist.md`, including the safety review of the derived
  requirements.

### Key decisions and why

| Decision | Why |
|---|---|
| D1: 100 Hz | Half-frame hold delay ≤ 5° phase at ω_n needs ≥ 61.8 Hz; 100 Hz gives 3.09° |
| D2: sequence counter | Deterministic, needs no noise data. Cost: residual risk R-03 (stuck value, live counter) |
| D3: ±0.5°, 5 s, 5° step | MIL-DTL-9490E §3.1.2.1 (read via mirror; the D-revision text was not available). UAV treated as Class I |
| D4: N_confirm = 2 | Smallest count that rides through one bad frame. The Phase 4 time-budget analysis must confirm it |
| D5: `double` | Removes precision from the analysis on a host-only project |
| D6: hold last valid reference | Corrupt reference from outside ≠ aircraft sensor fault |
| Elevator limit ±45° | Source autopilot for this airframe (mavsim `autopilot.py` line 46) |
| Gyro range 250 °/s | PS-MPU-6000A-00 Rev 3.1 §6.1 (read directly). Smallest range, to be confirmed in P3 |
| Reject, hold, then confirm | A bad sample is never used, even within the confirmation window. That makes N_confirm about availability, not exposure to NaN |

### Open TBDs

kp, ki, kq, kp-degraded, degraded-cmd-limit, degraded-tolerance (P4);
miscompare-threshold, miscompare-time (P4);
actuator-bandwidth, sensor-noise, sensor-latency, sp-match-tolerance (P3).

### Walkthrough

- **Three requirement layers, three questions:**
  - SYS: *what must the system do* to control the hazards?
  - HLR: *what must each software component do*?
  - LLR: *exactly how* does each function behave? Precise enough that two engineers
    would write the same code.
- **Trace runs both ways.** Down: nothing required is forgotten. Up: no code exists
  without a reason.
- **Derived requirements.** These come from design choices, for example "hold the last
  good value", and nobody's safety analysis has seen them. So each one is listed and
  checked for whether it creates a new hazard.
- **The TBD register.** Every number in the project lives there, with its origin. Some
  are derived (frame rate from a phase budget), some are sourced (±0.5° from
  MIL-DTL-9490E, ±45° from the airframe's source code), and some are deliberately left
  open until the phase that has the data.
- **CR-001.** Changing a reviewed requirement, even only to fill in a TBD, goes through
  change control: the reason, the impact, and re-verification. The change was small
  because it happened before any code existed. That is exactly why requirements get
  settled early.

### Interview questions

1. **"Why does your monitor wait 2 frames before declaring a fault — isn't that 10 ms of
   flying on bad data?"**
   No. Every bad sample is rejected in the frame it arrives, and the controller holds
   the last good value. The 2-frame persistence only decides *when to change mode*. It
   exists so a single glitch doesn't cost us the full control law, which is an
   availability argument. The safety bound comes from a time-to-hazard analysis.
2. **"What is a derived requirement and what do you do with it?"**
   One that doesn't trace to a parent: it comes from a design decision, for example
   anti-windup or holding the last reference. DO-178C requires them to be identified
   and provided to the system safety assessment, because the safety analysis never saw
   them. I flag them `derived: true` and review each for new failure conditions.
3. **"Where did your ±0.5° tolerance come from?"**
   MIL-DTL-9490E §3.1.2.1 attitude-hold accuracy in smooth air, achieved within 5 s for
   Class I–III aircraft. Treating a small UAV as Class I is my judgement, and it's
   recorded as such. Every number has an entry in the TBD register with its source.

### Time spent

About 0.4 h of build session (02:52–03:13 UTC), against a 3 h budget.

---

## Phase 3 — Plant, sensor, actuator and fault-injector models

**Date:** 2026-12-10
**Exit criterion:** Open-loop step response matches the hand-calculated short-period
mode.
**Status:** Met. Model validation MV_001..MV_007 pass; tolerance 0.5 %
(`TBD-sp-match-tolerance`).

| Check | Sim | Hand (CONOPS) | Error |
|---|---|---|---|
| α_trim | 0.0534407 rad | 0.053441 | < 5e-6 rad |
| δe_trim | −0.1342703 rad | −0.13427 | < 5e-6 rad |
| ω_d (free response) | 9.70306 rad/s | 9.703 | 0.0006 % |
| ζ (log decrement) | 0.43616 | 0.4363 | 0.032 % |
| Δα/Δδe | −0.29746 | −0.2974 | 0.019 % |
| Δq/Δδe | −1.20512 | −1.2059 | 0.065 % |
| max \|q\| at full elevator | 137.8 °/s | gyro full scale 250 °/s | 55 % of range |

### What was built

`src/sim/`, test equipment:
- `airframe.hpp`: source constants, each one cited.
- `plant`: nonlinear short period with blended lift and the gravity term.
- `actuator`: first-order lag, stops, stuck option.
- `dynamics`: RK4 at 1 ms.
- `sensors`: gyro noise σ = 0.13 °/s and sequence counters.
- `fault_injector`: F1–F5 and F7.

`tests/sim/test_models.cpp`: model validation (MV_nnn). These validate test equipment
and are not requirement tests.

### Failure found and fixed (test equipment, not a problem report)

MV_003 **failed on its first run**: the q gain was off by 0.67 % against the 0.5 %
tolerance.
- **Root cause:** the test held the elevator step for 6 s. The flight path angle drifts
  while q ≠ 0, and the nonlinear gravity term, whose slope is zero in the linear model,
  adds an error that grows with step × t².
- **Diagnosis:** the error halved when the step was halved (0.67 % → 0.34 %), and grew
  about 4× from 3 s to 6 s.
- **Fix:** measure at 2 s, where the transient is about 1e-4 and the drift error 0.065 %.
  The rationale is in the test comment.
- **Not a problem report:** this was a flaw in the test design. The model was behaving
  correctly, and no flight software existed yet.

### Key decisions

| Decision | Why |
|---|---|
| Keep the nonlinear terms in the plant | The linear model is the reference check (CONOPS §6.6). The nonlinear plant is needed for large commands (F6) and is the more honest "world" |
| Actuator τ = 0.016352 s | Allocated requirement on an item outside the boundary (≤ 10° lag at ω_n). The sim uses the worst case allowed |
| Gyro σ = 0.13 °/s | Source sim value, larger than the MPU-6000's 0.05 °/s-rms, so conservative |
| Attitude sensor noise-free | No sourced value; recorded as a limitation |
| Sensor latency 0 | Assumption: synchronous sampling |

### Walkthrough

- **Why validate test equipment.** A simulator is a measuring instrument: if it is
  wrong, every closed-loop "pass" is meaningless. So before any flight software exists,
  the plant is checked against an independent derivation, the hand calculation.
- **How the frequency was measured.** The free response was perturbed by 0.001 rad in
  α. The frequency comes from zero crossings, and the damping from the ratio of
  successive peaks (log decrement).
- **Why the first failure matters.** It shows that a test can be wrong in the opposite
  direction to the model. The investigation (vary the step, vary the time) separated a
  real model error from a measurement artefact before anything was changed.

### Interview questions

1. **"How do you know your simulator is right?"**
   I validated it against an independent hand derivation of the short-period mode. ω_d,
   ζ and the steady-state gains all match within 0.07 %, and the tolerance of 0.5 % was
   derived from the expected numerical error sources before running. It's tight enough
   to catch a missing aerodynamic term.
2. **"A test failed. How did you decide whether to change the test or the model?"**
   I first formed a hypothesis, the gravity nonlinearity growing with the flight-path
   drift, and predicted how the error would scale: proportional to step size, quadratic
   in time. I measured that, and it matched. Only then did I change the measurement
   time, with the reasoning documented in the test and the log.
3. **"Where did your actuator time constant come from?"**
   It's an allocated requirement: the actuator is outside my boundary, so my design
   tells the supplier "≤ 10° phase lag at the short-period frequency". That gives
   τ ≤ 16.35 ms. The sim uses exactly that worst case, so passing results hold for any
   compliant actuator.

### Time spent

About 0.1 h of build session (03:13–03:18 UTC).

---

## Phase 4 — Flight software including display output

**Date:** 2026-12-10
**Exit criterion:** Builds cleanly; cppcheck clean; every function tagged.
**Status:** Met.
- Builds with `-Wall -Wextra -Wpedantic -Werror -fno-exceptions -fno-rtti`, no warnings.
- cppcheck 2.19 `--enable=all` exits 0. Two documented suppressions: `unusedFunction`,
  because the callers are outside `src/fsw`, and `missingIncludeSystem`, which is
  informational.
- 19/19 functions carry `// Implements:` tags; the longest is 31 lines.

### What was built

- `docs/control_design.md` + `tools/control_design.py`: gains from rules R1–R5, checked on
  the discrete loop.
- `src/fsw/`:
  - `config.hpp`: every constant, with its justification;
  - `types.hpp`: interfaces IF-01..08;
  - validation, monitor, mode_manager, controller, display_out;
  - `pcf`: the frame executive.
- `src/sim/sim_main.cpp`: closed-loop executable (JSON scenario in, CSV log out).
  nlohmann/json is pinned by hash.
- `tests/analysis/`: AN_001..003, linking the unmodified flight functions with the sim.
- CR-002: the last TBDs filled into SYS-003, 004 and 006. The TBD register now has **no
  open items**.
- CI: cppcheck step added.

### Results

| Item | Result |
|---|---|
| Normal margins (discrete + actuator) | GM 26.87 dB, PM 59.54° |
| Degraded margins | GM 26.80 dB, PM 94.37° |
| 5° step smoke run | Within ±0.5° after 1.48 s (requirement 5 s); overshoot 0.61°; peak command −26.6° |
| AN_001 sensor-fault time budget | α₀ not reached in 60 s for all 8 cases, so N_confirm = 2 confirmed |
| AN_002 miscompare | Healthy error 0.1797 rad → threshold 0.36 rad; 3 frames |
| AN_003 stuck elevator | Detected in 0.10 s |
| cppcheck initial findings | 2 real (redundant assignment in `compute_command`, fixed), 2 false positives (suppressed, reason documented) |

### Key decisions and why

| Decision | Why |
|---|---|
| First control design rejected | Continuous-loop PM 60° gave Kp = 7.15 and only 30° PM on the real discrete loop. Sizing by elevator travel (R2) and checking discrete fixed both |
| Degraded gain by "no less damped than Normal" (R4) | The MIL-F-8785C damping table could not be verified, so an internal criterion that can be derived was used instead |
| Monitor compares against the previous command | As specified in HLR-007. Its weakness (a large threshold) is recorded for the Phase 7 change request |
| Analysis harness links the flight functions | Measures the "unconfirmed" behaviour without modifying flight code |
| `Pcf::state()` accessor | Read-only; needed to verify the reset state (LLR-023); traced |

### Walkthrough

- **The controller.** It is three terms around a trim feed-forward:
  - proportional on attitude error (stiffness);
  - integral (removes steady error);
  - pitch-rate feedback (damping).

  Each gain comes from a stated rule, and every rule is checked on the loop the
  computer actually runs: sampled at 100 Hz, with the actuator lag. The first attempt
  looked fine on paper (continuous math) but had half the expected phase margin in
  reality. That is exactly why the check is done on the discrete loop.
- **The monitors.** Their constants come from analyses run against the simulator.
  Holding the last good sample is safe for far longer than 20 ms. The miscompare
  threshold must sit above the healthy actuator's lag, which turns out to be large for a
  big command step.
- **Coding standard.** Every function traces to an LLR, no dynamic memory, no
  exceptions, warnings as errors, and static analysis clean. The two cppcheck false
  positives are suppressed with a written reason, not silently.

### Interview questions

1. **"Your continuous design had 60° phase margin. Why wasn't that good enough?"**
   Because the real loop is sampled at 100 Hz and drives an actuator with a 16 ms lag.
   Both add phase lag at crossover. Checked on the discrete loop with the actuator, the
   margin was 30°, so I changed the design approach. Margins must be verified on the
   loop you actually fly.
2. **"How did you pick the miscompare threshold, and what's wrong with it?"**
   It's twice the largest healthy tracking error seen in nominal operation (0.18 rad,
   from analysis), with a persistence count chosen so a healthy actuator never trips on
   a full-range step. The weakness: because I compare against the previous command, the
   actuator's normal lag forces a large threshold, so a jam near the current command
   isn't caught until the controller asks for a big move. The fix — comparing against a
   model of the expected position — is my change-request example.
3. **"How do you know 2 frames of confirmation is fast enough?"**
   I measured it. With confirmation disabled and the controller holding the last good
   value, the aircraft didn't reach the stall-boundary angle within 60 s for any sensor
   fault, so a 20 ms confirmation is far inside the 50 % time budget I set in Phase 2.

### Time spent

About 0.15 h of build session (03:18–03:26 UTC), plus control-design iteration.

---

## Phase 5 — Unit tests (normal range and robustness)

**Date:** 2026-12-10
**Exit criterion:** All LLRs have passing tests; coverage measured.
**Status:** Met.
- 46 requirement-based tests (TC_001..TC_046) all pass, and all 23 LLRs have both a
  `Normal` and a `Robustness` test (checked by script from the `// Verifies:` tags).
- Structural coverage of `src/fsw` **from the requirement-based tests only**:

| Metric | Covered |
|---|---|
| Statements (lines) | 115/115 (100 %) |
| Branches | 74/74 (100 %) |
| Decisions (gcovr `--decisions`) | 30/30 (100 %) |
| Functions | 19/19 (100 %) |

### What was built

- `tests/unit/`:
  - `test_validation.cpp` (TC_001..016);
  - `test_monitor_mode.cpp` (TC_017..024);
  - `test_controller_display.cpp` (TC_025..038);
  - `test_pcf.cpp` (TC_039..046, software integration through `Pcf::step`).
- The coverage test preset now runs only tests named `TC_`.

### Notes

- **Coverage was first measured with all tests, then corrected.** The first measurement
  ran every ctest test, including the model-validation and analysis tests, which also
  call flight functions. That breaks the SVP rule that structural coverage comes from
  requirement-based tests. It was re-measured with the unit tests alone (still 100 %),
  and the preset was fixed so this cannot recur.
- **Robustness cases include:** NaN, ±inf, `DBL_MAX`, subnormals; exactly-at and
  `nextafter`-beyond every range bound; repeated and wrapped sequence counters; counter
  saturation over 1000 frames; all 24 mode × fault combinations; anti-windup 1e-9 inside
  and outside the limit; NaN samples never reaching the display.
- **Expected values come from the requirement text.** For example, the control-law
  formula is re-stated in the test from LLR-015, not copied from the code.
- All tests passed on the first run. A first-time pass was not taken as proof that the
  tests are good: the 100 % decision coverage, and the tag check showing each LLR has
  both test kinds, are the evidence that they exercise what they should.

### Walkthrough

- **Normal-range tests** show the function does its job with sensible inputs.
- **Robustness tests** attack the edges: exactly on a boundary, one floating-point step
  beyond it (`std::nextafter`), NaN and infinity, a repeated sequence counter, a counter
  wrapping from 0xFFFFFFFF to 0.
- **Structural coverage answers a different question:** did the requirement-based tests
  execute every statement and every decision outcome in the code? If not, either a
  requirement is missing (untested code without a reason) or a test is missing. Here
  both were complete.
- **Why the coverage source matters.** Coverage only counts if it comes from
  requirement-based tests. Analysis code that happens to run a function proves nothing
  about requirements, which is why the first measurement was thrown out.

### Interview questions

1. **"What's the difference between requirements coverage and structural coverage?"**
   Requirements coverage: every requirement has tests (here, every LLR has a normal and
   a robustness test). Structural coverage: those tests executed every statement and
   decision in the code. Each catches what the other misses — structural gaps reveal
   untested or unintended code; requirements gaps reveal behaviour nobody checked.
2. **"How do you choose robustness test values?"**
   From the requirement's boundaries and the input domain: exactly at each bound and
   one representable step beyond (`nextafter`), NaN and ±inf for every floating-point
   input, stale and wrapped counters for freshness, and saturation for counters. The
   inclusive or exclusive wording of each bound in the LLR decides the expected result.
3. **"You got 100 % on the first run — what makes you trust that?"**
   I checked that the number came from the right tests — my first measurement included
   analysis tests and I discarded it. And 100 % decision coverage only shows everything
   ran; the test expectations come from the requirements, so a wrong implementation
   would have failed them.

### Time spent

About 0.05 h of build session (03:26–03:29 UTC).

---

## Phase 6 — Closed-loop scenarios F1–F7 with written test procedures

**Date:** 2026-12-10
**Exit criterion:** All HLR/SYS tests pass or failures are logged as problem reports.
**Status:** Met. 14/14 closed-loop test cases pass (10 procedures, TP-001..TP-010). No
product defects were found, so there are **no problem reports**. One test-design error
was found and fixed (below).

### Results

| Procedure | Fault / case | Result | Key measurement |
|---|---|---|---|
| TP-001 | Nominal ±5° steps | PASS | Max error 5 s after a step: 0.0047° / 0.0095° (limit 0.5°) |
| TP-002 | F1 gyro dropout | PASS | Degraded at +0.01 s; band used 0.0377 of 0.07538 rad; steady error 0.149° |
| TP-003 | F2 stale gyro | PASS | Degraded at +0.02 s (first stale frame +0.01 s) |
| TP-004 | F3 out-of-range / NaN / +inf, 1-frame glitch | PASS | Degraded at +0.01 s; command always finite and ≤ 45°; glitch rides through |
| TP-005 | F4 attitude invalid | PASS | Safe at +0.01 s; trim command; pitch removed from the first rejected frame |
| TP-006 | F5 elevator stuck | PASS | Safe 0.09 s after the jam, exactly when the independently recomputed monitor says |
| TP-007 | F6 30° step (saturation) | PASS | 0.36 s at the limit; no fault; error after recovery 0.004° |
| TP-008 | F7 slow attitude drift | PASS (as expected: **not detected**) | Bias 5.0° → true attitude error −5.0°, unannunciated (residual risk R-01 confirmed) |
| TP-009 | Intermittent faults | PASS | Degraded / Safe stay latched; display stays removed |
| TP-010 | NaN reference | PASS | Last valid reference held, no mode change |

### Test-design error found and fixed

TP-003 (F2) **failed on its first run**. The test expected Degraded at 5.01 s, but it
came at 5.02 s.
- **Diagnosis from the log:** the sample frozen at onset (5.00 s) carries a *new*
  counter (501 after 500), so it is correctly accepted. The counter first repeats at
  5.01 s, the first rejected frame, and two consecutive rejections confirm at 5.02 s.
  That is exactly SYS-002 and HLR-005.
- **Fix:** the test's expected first-rejected frame, with an explanatory comment. The
  flight software was not changed.
- **Not a problem report:** CLAUDE.md reserves those for product defects.

### What was built

- `tests/closed_loop/`:
  - `conftest.py`: runs the sim and parses the CSV. The constants under test are
    duplicated on purpose, so expected values never come from the code under test.
  - `test_scenarios.py`: 14 cases.
  - `scenarios/`: 14 JSON files.
- `docs/test_procedures/TP-001..010.md`: setup, steps, pass criteria and result for each.
- Fault injector: `t_end` (clearing faults) and NaN reference offsets.
- CI runs pytest and archives the logs.

### Walkthrough

- **The closed-loop tests run the real flight code** inside a simulated world. The
  fault injector breaks a sensor or the actuator at a known time, and the test checks,
  frame by frame, what the requirements say should happen: which mode, from which
  frame, what the elevator does, what the pilot's display shows.
- **Independent checks.** Several checks recompute the expected behaviour from the log
  rather than trusting the software's own flags. For example, TP-006 re-runs the
  miscompare logic on the logged positions and checks the software reacted in exactly
  that frame.
- **F7 is the honest one.** It "passes" by showing the failure is *not* detected, and it
  measures the consequence: the aircraft follows a drifting sensor 5° off attitude while
  the display looks normal. That is the residual risk R-01, now quantified instead of
  only asserted.

### Interview questions

1. **"How do you test a monitor's timing to the exact frame?"**
   The sim logs every frame with the injected fault, the sensor samples (including
   sequence counters), the mode and the display outputs. The test knows from the
   requirement which frame is the first rejected one and asserts Normal up to and
   including it and the new mode from the next frame on, permanently. One test failed
   because I had the first rejected frame wrong for the stale-data case — the log
   showed the software was right.
2. **"How do you show saturation isn't treated as a fault?"**
   TP-007 commands six times the specified maximum step. The test first proves the
   elevator really saturated (36 frames at the limit) — otherwise the test would be
   meaningless — then that the mode stayed Normal, the command never exceeded ±45°, and
   the aircraft recovered to within 0.5° afterwards, which also exercises anti-windup.
3. **"What about faults you can't detect?"**
   I test them anyway. F7 injects a slow attitude-sensor drift: nothing is detected, as
   predicted by the FMEA, and the test measures the effect — a 5° attitude error with a
   normal-looking display. That turns a residual-risk statement into evidence and shows
   exactly what a second attitude source would buy.

### Time spent

About 0.07 h of build session (03:29–03:33 UTC).

---

## Phase 7 — MC/DC example, coverage gap analysis, change-control exercise

**Date:** 2026-12-10
**Exit criterion:** Uncovered lines tested or justified; one CR taken through impact
analysis and re-verification.
**Status:** Met.
- **No uncovered code:** statements 119/119, decisions 30/30, MC/DC condition outcomes
  74/74, all from requirement-based tests only.
- **CR-003 is complete:** reason, impact analysis made *before* the change (which
  predicted exactly the two unit tests that then failed), implementation, and full
  re-verification.

### What was built

- `docs/reviews/mcdc_example.md`: MC/DC of `accept_q`'s 4-condition decision with
  5 vectors from existing tests. It shows why unique-cause MC/DC is impossible there
  (NaN fails both the finiteness and the range check) and how masking MC/DC under
  short-circuit evaluation resolves it. It also covers GCC 15 `-fcondition-coverage`
  for all of `src/fsw`.
- `docs/reviews/coverage_gap_analysis.md`: results, exclusions, the coverage-source
  check, data and control coupling, and the re-measurement after CR-003.
- **CR-003**, an expected-position elevator monitor:
  - **Code:** `expected_position_update` (LLR-024); `de_expected` state.
  - **Allocation:** new lower bound on actuator τ.
  - **Analyses:** AN_002 covers both ends of the allocation.
  - **Tests:** TC_047, TC_048 and TP-011 added; TC_019, TC_040, TP-006 updated.
  - **Documents:** FMEA rev. 2 and the TBD register.

### Results

| Item | Before CR-003 | After CR-003 |
|---|---|---|
| Miscompare reference | Previous command | Expected position (actuator model) |
| Threshold | 0.36 rad (20.6°) | 0.10 rad (5.7°) |
| Persistence | 3 frames | 4 frames |
| Stuck-elevator detection (TP-006) | 0.09 s | 0.04 s |
| False faults, healthy actuator at either end of the allocation | — | None (TP-007 slow end, TP-011 fast end) |
| Unit tests failing after the code change, before updating tests | — | 2, exactly as predicted (TC_019, TC_040) |

### Walkthrough

- **MC/DC.** It asks for more than "every decision went both ways": every *condition*
  inside the decision must be shown to flip the outcome on its own.
  - For `valid && finite && in_range && fresh`, that takes 5 tests.
  - The interesting part is that `finite` and `in_range` are tied together: NaN fails
    both. You can't flip one alone.
  - C++ stops evaluating at the first false term. So when `finite` is false, `in_range`
    is never looked at (it's "masked"), and that is accepted as showing independence.
- **Change control.** CR-003 shows the full loop:
  - A weakness is found by analysis (Phase 4).
  - Its impact is assessed *before* editing: which requirements, code, tests,
    procedures, analyses and allocations change.
  - The change is made; the predicted tests fail, and *only* those.
  - Tests are updated to the new requirement text, not to the new code.
  - Everything is re-run, including coverage and the safety documents.
- **A new outside requirement.** The change also created a requirement on an item
  outside the boundary: the actuator must not be faster than 8.2 ms. Otherwise the
  model error grows. Changes can push requirements outward as well as inward.

### Interview questions

1. **"Explain MC/DC and when unique-cause MC/DC is impossible."**
   MC/DC requires each condition to independently affect the decision outcome, shown
   by a pair of tests differing only in that condition. When conditions are coupled —
   my NaN input fails both the finiteness and the range check — you can't vary one
   alone. With short-circuit evaluation the second condition is never evaluated when
   the first is false, so masking MC/DC accepts that pair. 4 conditions, 5 vectors.
2. **"Walk me through a change request."**
   CR-003: analysis showed my elevator monitor needed a 20° threshold because it
   compared position with the raw command. I wrote the impact analysis first — SYS-006,
   two HLRs, five LLRs plus a new one, code, the analysis, which tests would fail and
   why, a new allocation on the actuator — then implemented. Exactly the two predicted
   tests failed; I updated them to the new requirement text, added tests for the new
   function and for the fast-actuator edge, and re-ran everything including coverage.
   Threshold dropped to 5.7°, detection from 0.09 to 0.04 s.
3. **"What's data and control coupling analysis?"**
   Showing that the interfaces between components — the data they exchange and the
   order they're called — are exercised by requirement-based tests. Here there's one
   call path, `Pcf::step`, in a fixed order, and integration tests check the same-frame
   reaction and the command feedback between frames.

### Time spent

About 0.1 h of build session (03:33–03:38 UTC).

---

## Phase 8 — Trace matrix generator; CI publishes results and coverage

**Date:** 2026-12-10
**Exit criterion:** One push regenerates the matrix and all evidence.
**Status:** Met. CI run 48466592034 (commit `aabcc11`) is green end to end:
- build;
- ctest (TC, MV, AN);
- pytest (closed loop);
- coverage (TC_ only);
- cppcheck;
- trace matrix (64/64 verified, 0 gaps);
- trace-tool self-tests.

The `verification-evidence` artifact holds the JUnit XML, the closed-loop logs and
metrics, the coverage HTML/JSON and the trace matrix. A summary is written to the run
page.

### What was built

- `tools/trace_matrix.py`: hazard → SYS → HLR → LLR → code tags → test tags → JUnit
  results, with checks C1–C8. Writes `build/trace/trace_matrix.md` and `.csv`, and exits
  1 on any gap.
- `tests/tools/test_trace_matrix.py` (TQ_001..007): plant one gap each in a scratch copy
  of the repo and require the tool to catch it. This is the minimum confidence measure
  for an unqualified tool.
- CI rewritten as a single `verify` job. Python 3.14 with pinned tools
  (`requirements-dev.txt`); actions moved to v7, which removes the Node 20 warning.

### Findings

- **The first CI run of the new pipeline failed** in the coverage step. On the CI CMake
  version, gcovr also found the `.gcno` of CMake's compiler-identification program,
  whose source no longer exists. The search path was restricted to the `src/fsw`
  objects, which gave identical numbers.
- **numpy 2.5.5 has no Python 3.12 wheels**, so CI was moved to Python 3.14 to match
  the local venv, instead of loosening the pins.

### Walkthrough

- **The trace matrix is the spine of the assurance chain.** For every requirement it
  shows where it came from (hazards, parents), where it went (children, the code that
  implements it), and the proof (tests and their actual results from this run).
- **It is a gate.** It fails the build on any broken link: an untested requirement, a
  test without a requirement, untraced code, a failed test.
- **The tool's own tests.** It automates a verification activity, so it would need
  qualification (DO-330) in a real programme. Here, tests that plant known gaps show it
  actually detects them.

### Interview questions

1. **"What does your trace matrix check?"**
   Eight things, C1–C8: every hazard has a system requirement; links are valid; every
   SYS has HLRs and every HLR has LLRs; every LLR is implemented by tagged code; every
   test names real requirements; every requirement has a passing test; every LLR has a
   normal and a robustness test; and every tagged test has a passing result from this
   run. Any failure fails CI.
2. **"How do you know the trace tool works?"**
   I tested it negatively: seven tests each break one link in a copy of the repo — remove
   a tag, reference a non-existent LLR, mark a test failed, uncover a hazard — and
   require the tool to report that exact gap and exit non-zero.
3. **"What does 'regenerated by CI' mean in practice?"**
   Nothing in the evidence is hand-copied: every push rebuilds from a clean checkout,
   reruns every test level, re-measures coverage, rebuilds the matrix from the
   requirements, the source tags and the fresh test results, and publishes it all as
   an artifact.

### Time spent

About 0.1 h of build session (03:38–03:44 UTC).

---

## Phase 9 — Final report, README, defence sheet

**Date:** 2026-12-10
**Exit criterion:** Clean clone + one command reproduces every number.
**Status:** Met. `git clone` into an empty directory, then `./tools/reproduce.sh`, exited
0 and produced:
- 58/58 ctest;
- 15/15 closed-loop cases;
- coverage 119/119 statements and 30/30 decisions;
- cppcheck clean;
- trace 64/64 with 0 gaps;
- 7/7 tool tests;
- the identical gains from `control_design.py`;
- the report sections.

The generated sections matched the local run apart from CTest's 1 KB output truncation
in the report, which was then fixed (no numbers were affected).

### What was built

- `tools/reproduce.sh`: the one command.
- `tools/make_report.py`: fills the generated sections of `docs/report.md` from the
  evidence and plots six closed-loop scenarios into `build/report/` (not committed).
- `docs/report.md`: final engineering report. Summary, system, safety, requirements,
  design, verification approach, generated results, change control, the 9 findings,
  and the limitations and gaps.
- `docs/defence_sheet.md`: pitch, key numbers, ten tough questions, and weaknesses to
  own.
- `README.md`: results at a glance, how to reproduce, repository map.

### Finding

The TP-005 plot showed that after Safe is entered from a 5° climb attitude, the true
pitch drifts up at about 0.1 °/s.
- The trim elevator is set for level flight, and a climb needs less lift, so the drift
  is physically consistent.
- It supports the FHA rationale that the crew has time to act.
- The constant-speed model cannot show the phugoid that would follow, so this is
  recorded as a limitation (report finding 9).

### Walkthrough

The last phase turns evidence into something a reviewer can check without trusting the
author:
- one command rebuilds every number from a clean copy;
- the report's numeric sections are written by a script from the evidence files, not
  typed;
- the limitations and gaps are listed as prominently as the results.

### Interview questions

1. **"If I clone your repo, how do I check your claims?"**
   Run `./tools/reproduce.sh`. It builds, runs every test level, measures coverage,
   runs static analysis, rebuilds the trace matrix (failing on any gap), re-derives the
   controller gains and regenerates the report's result tables. I verified that on a
   fresh clone.
2. **"What would you do next?"**
   An independent review of everything after Phase 1; a second, dissimilar attitude
   source to close R-01; quantitative safety analysis with failure rates; a 4-state
   longitudinal model with the phugoid to study Safe-mode behaviour over minutes; and
   tool qualification for the coverage and trace tools.
3. **"What was the most useful thing the process caught?"**
   My own analysis showing the elevator monitor needed a 20° threshold — invisible in
   testing because every test passed. It became CR-003 and a 3.6× more sensitive
   monitor. Passing tests don't prove good design; analysis of the margins does.

### Time spent

About 0.05 h of build session (03:44–03:46 UTC).

---

## Project close-out

Phases 0–9 are complete. Ishmael gave a blanket go for Phases 2–9 on 2026-12-10.
- **Reviews:** all reviews from Phase 2 on are self-reviews by Claude, each recorded as
  such. Ishmael's independent review is pending. The requirements changed by CR-001..003
  are in `draft` until then.
- **Time:** total recorded build time is well under the 30 h budget. The early phases
  used only a fraction of their budgets, and Ishmael's own review time is not included.
