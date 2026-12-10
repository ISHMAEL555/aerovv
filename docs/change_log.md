# Change log (change control)

Each change to a reviewed requirement gets a change record (CR): the reason, what is
affected, an impact analysis and the re-verification done. A requirement changed by a
CR returns to `status: draft` until it is re-reviewed.

---

## CR-001 — Resolve Phase 2 TBDs in system requirements

| Field | Content |
|---|---|
| Date | 2026-12-10 |
| Raised in | Phase 2 |
| Reason | SYS-001, SYS-002, SYS-005, SYS-009 and SYS-013 were reviewed with `TBD-` placeholders. Phase 2 resolved those values (decisions D1–D4, [TBD register](tbd_register.md)). |
| Requirements affected | SYS-001 (tolerance ±0.5°, 5 s, 5° step), SYS-002 and SYS-005 (rejection conditions, 2-frame confirmation, freshness by sequence counter), SYS-009 (±45° limit), SYS-013 (same-frame display removal) |
| Change type | Values and wording made concrete. No change to intent, hazards or allocation. |

**Impact analysis:**

| Item | Impact |
|---|---|
| Hazards / FHA | None. Same hazards. Confirming within 2 frames speeds up the response to HAZ-02 and HAZ-03. |
| FMEA | The freshness choice (sequence counter) adds residual risk R-03, a stuck value with a live counter. FMEA rev. 1. |
| CONOPS | IF-02 and IF-03 freshness indication defined. §7 TBD table superseded by the TBD register. CONOPS rev. 2. |
| HLR / LLR | Written after this CR, so they use the resolved values directly. |
| Code / tests / procedures | None exist yet. |
| Trace | No trace links changed. Same IDs, same hazards. |

**Re-verification:** the Phase 1 exit check was re-run after the change (every HAZ still
traced; one "shall" each; all fields present). The five changed requirements are back
to `draft` pending re-review by Ishmael.

---

## CR-002 — Resolve Phase 4 TBDs (gains, degraded band, miscompare)

| Field | Content |
|---|---|
| Date | 2026-12-10 |
| Raised in | Phase 4 |
| Reason | The control design ([control_design.md](control_design.md)) and analyses AN_001..003 resolved the last open TBDs. Reviewed SYS-003, SYS-004 and SYS-006 still contained `TBD-` names. |
| Requirements affected | SYS-003 (±0.5° degraded tolerance), SYS-004 (±0.07538 rad band), SYS-006 (0.36 rad, 3 frames). Also draft HLR-007, 014, 015, 016 and LLR-010, 011, 015, 017 (values inserted; not yet reviewed, so no status change needed). |
| Change type | Values only. No change to intent, hazards or allocation. |

**Impact analysis:**

| Item | Impact |
|---|---|
| Hazards / FHA / FMEA | None. The miscompare threshold limitation (a jam near the commanded position goes undetected until the command moves away by more than 0.36 rad) is recorded in control_design.md §4 as a candidate for change in Phase 7. |
| Code | `src/fsw/config.hpp` holds the same values; code written in this phase. |
| Tests | None existed for these values yet; unit tests (Phase 5) use them from config.hpp. |
| Trace | No links changed. |

**Re-verification:** requirement check script re-run (PASS); AN_001..003 pass with the
configured values. SYS-003, 004 and 006 returned to `draft` pending re-review.

---

## CR-003 — Elevator miscompare against an expected-position model

| Field | Content |
|---|---|
| Date | 2026-12-10 |
| Raised in | Phase 7 (change-control exercise; weakness found by analysis in Phase 4) |
| Reason | AN_002 showed the original monitor needed a 0.36 rad (20.6°) threshold. Comparing the position with the *previous command* includes the actuator's normal lag, which reaches 0.18 rad after a 5° step. A jam was therefore detected only after the command moved more than 20.6° away from it ([control_design.md](control_design.md) §4). |
| Change | The FSW keeps an expected elevator position: an exact discrete first-order model of a healthy actuator, driven by the limited command. The miscompare uses \|position − expected\|. To bound the model error, the actuator allocation gains a **lower** bound: τ ∈ [0.008176, 0.016352] s (the model uses the middle, 0.012264 s). |
| Requirements affected | SYS-006 (statement, rationale, acceptance), HLR-007, HLR-020 (now defines the model), LLR-010, LLR-011, LLR-022, LLR-023; **new LLR-024**. All back to `draft`. |

**Impact analysis** (done before changing anything):

| Item | Impact | Action |
|---|---|---|
| Hazards / FHA | None new. Exposure to HAZ-04 is reduced (more sensitive detection). | None |
| FMEA | FM-07/08/09 detection mechanism changed; detection more sensitive. | FMEA rev. 2 |
| Allocation to the actuator (outside the boundary) | New lower bound on τ: a new requirement on the supplier. | TBD register; sim actuator τ made configurable |
| Code | `config.hpp` (gain, threshold, frames); `monitor` (new `expected_position_update`, `miscompare_frame` argument); `pcf` (state `de_expected`, order, reset). | Changed |
| Analyses | AN_002 must cover both ends of the τ range; AN_003 re-run. | AN_002 rewritten |
| Unit tests | **Predicted to fail:** TC_019 (0.1 and 0.2 rad differences are now above the 0.10 threshold) and TC_040 (3 → 4 frames). TC_045/046 must also check `de_expected`. New LLR-024 needs tests. | Updated; TC_047, TC_048 added |
| Closed-loop tests | TP-006 recomputes the monitor, so it must use the model. Healthy-actuator behaviour must be shown at the fast end of the allocation. | TP-006 updated; TP-011 added |
| Procedures / trace | TP-006 text; new TP-011; LLR-024 adds trace links. | Updated |
| Coverage | One new function and one new state variable; re-measure. | Re-measured |

**Re-verification (results):**

| Check | Result |
|---|---|
| AN_002 (new) | Largest healthy \|pos − expected\| in nominal flight, both τ = 0.0491 rad → threshold 0.10 rad (2×, rounded up); full-range step stays above it for 3 frames → **4 frames** |
| AN_003 | Stuck elevator detected after **0.04 s** (was 0.10 s) |
| Unit tests before updating them | 2 failures, **exactly the two predicted** (TC_019, TC_040). No unexpected failures |
| Unit tests after updating them to the changed requirements | 48/48 pass (TC_001..TC_048) |
| Closed loop | 15/15 pass. TP-006: Safe 0.04 s after the jam. TP-011 (τ = 0.008176 s, ±5° and 30° steps, 42 frames saturated): no false fault. The largest healthy \|pos − expected\| was 0.131 rad, above the threshold for single frames but never for 4 in a row, as AN_002 predicted |
| Coverage (TC_ only) | Statements 119/119, decisions 30/30, functions 22/22, MC/DC condition outcomes 74/74 (100 %) |
| cppcheck / tags | Clean; every function tagged |
| Requirement checks | Hazard trace PASS; SYS→HLR→LLR PASS (24 LLRs) |

**Note:** the first coverage re-run printed libgcov "different checksum" warnings. They
came from stale `.gcda` files of the pre-change build. A re-run from clean counters gave
the same numbers with no warnings.

**Result:** sensitivity improved 3.6× (0.36 → 0.10 rad); detection 0.10 → 0.04 s. A new
derived allocation (τ lower bound) has been placed on the actuator supplier.

---

## CR-004 — Rename Safe mode to Fallback mode; remove safe-state claims

| Field | Content |
|---|---|
| Date | 2026-12-10 |
| Raised by | External review 01: ER1-01, ER1-05, ER1-14, ER1-16 ([register](reviews/external_review_01.md)) |
| Reason | Commanding the elevator to trim is not a safe state. It is the trim deflection for one condition (wings-level, 25 m/s, ISA sea level, calm air). From any other condition the aircraft departs from trimmed flight; report finding 9 already shows a pitch-up drift of about 0.1 °/s after entry from a 5° climb. The name "Safe" and two rationales (SYS-007, FHA HAZ-08) claimed more than the evidence supports. |
| Change | (1) The mode is renamed **Fallback** everywhere it is live (code, tests, requirements, CONOPS, FHA, FMEA, procedures, report, CLAUDE.md). Historical records (phase log, CR-001..003, earlier review records) keep the name used at the time. (2) SYS-007 rationale rewritten: fallback is the least-bad response once attitude or elevator authority is lost, valid only at the design point, and it hands the aircraft to the remote pilot. (3) SYS-007 acceptance: the dangling "numerical tolerance set in Phase 2" (never set) replaced by an exact-equality criterion, which is what TC tests already check. (4) FHA HAZ-08 rationale no longer claims the aircraft stays near trimmed flight. No behaviour changes. |
| Requirements affected | SYS-005, 006, 007, 008, 010, 011; HLR-010, 011, 012, 013, 017; LLR-012, 013, 018. All to `draft` (SYS-007, 008, 010, 011 were `reviewed`). |

**Impact analysis** (done before changing anything):

| Item | Impact | Action |
|---|---|---|
| Hazards / FHA | No hazard added or removed. HAZ-08's Major classification was justified by the removed claim; the new rationale rests on the slow drift measured in TP-005. **Question Q-1 for Ishmael:** is Major still right for HAZ-08 without the "stays near trim" argument? **Decided 2026-12-10: keep Major.** | FHA rev. 1 (wording); classification unchanged |
| FMEA | Wording only (FM-05/07/09, §3). | FMEA rev. 3 |
| CONOPS | Mode table, IF-06 values, trim table; add the fallback envelope. | CONOPS rev. 4 |
| Code | `Mode::Safe` → `Mode::Fallback` (types.hpp, mode_manager.cpp, controller.cpp comment, config.hpp comment). Enum value 2 unchanged, so the sim CSV log format is unchanged. | Renamed |
| Unit tests | Mechanical rename of `Mode::Safe` in 4 files. **Prediction:** no assertion changes; 48/48 pass. | Renamed |
| Closed-loop tests | `SAFE` constant and two test names (`..._safe...` → `..._fallback...`). **Prediction:** 15/15 pass with identical measurements. | Renamed |
| Procedures | TP-005, TP-006, TP-009 wording. | Updated |
| Coverage | **Prediction:** unchanged (119/119, 30/30, 74/74, 22/22); no statement or decision changes. | Re-measure |
| Trace | Same IDs and links; two closed-loop test names change. **Prediction:** 64/64, 0 gaps. | Re-run |
| Report | Prose, findings 9 and limitations; generated tables change only in the two test names. | Updated, regenerated |

**Re-verification (results)**, from `rm -rf build && ./tools/reproduce.sh` (exit 0):

| Check | Predicted | Result |
|---|---|---|
| Build, `-Werror` | Clean | Clean |
| Unit tests | 48/48, no assertion changes | 48/48 (58/58 with MV_ and AN_). No assertion was changed, only the enum name |
| Closed loop | 15/15, identical measurements | 15/15; every measured value identical |
| Coverage (TC_ only) | Unchanged | Statements 119/119, decisions 30/30, branches 74/74, functions 22/22 |
| cppcheck | Clean | Clean |
| Trace | 64/64, 0 gaps | 64/64, 0 gaps |
| Report generated sections | Only test names change | One test name changed (`test_tp006_elevator_stuck_fallback`). The prediction said two; the TP-005 test reports no measurements, so its name does not appear in the generated tables |
| Leftover wording | None in live documents | `git grep` finds "Safe" only in historical records, this CR and the new "not a safe state" statements |

**Result:** the mode is named for what it does. SYS-007 states the fallback envelope and
no longer claims safety; its acceptance criterion is now exact equality instead of an
undefined tolerance. Behaviour, coverage and trace are unchanged. SYS-005..008, 010,
011 and the affected HLR/LLR are `draft` pending Ishmael's re-review. Q-1 (HAZ-08
classification) decided by Ishmael: keep Major.

---

## CR-005 — Freshness interface contract and counter progression check

| Field | Content |
|---|---|
| Date | 2026-12-10 |
| Raised by | External review 01: ER1-03, ER1-15, ER1-17, ER1-16 ([register](reviews/external_review_01.md)) |
| Reason | A sample was fresh if its counter merely **differed** from the previous one, so a backward jump, a reset or an old sample delivered out of order was accepted as new data. The interface contract (how the counter advances, what happens at start-up, whether sample age matters) was not written down. |
| Change | (1) **Contract** (CONOPS IF-02/IF-03): the sensor delivers one sample per frame and increments the 32-bit counter by exactly 1 per sample, wrapping from 0xFFFFFFFF to 0. **Sample age:** not checked and not applicable while sampling is synchronous with the frame and transport latency is negligible (ASM-12); if that assumption is removed, a timestamp and an age check are needed. **Start-up:** the first sample after initialisation has no predecessor and is fresh; until a sample is accepted the controller uses the trim defaults (HLR-003). (2) **Progression check:** a sample is fresh only if its counter is exactly the previous counter + 1 (mod 2³²). The latest counter is always recorded, so the check re-synchronises on the next frame. |
| Requirements affected | SYS-002, SYS-005 (statement, rationale, acceptance); HLR-001, HLR-002; LLR-004. All already `draft`. |

**Behaviour consequences** (stated before the change):

| Counter pattern | Before | After |
|---|---|---|
| k, k+1 (healthy) | fresh | fresh |
| k, k (frozen, F2) | 1 rejected frame per repeat | same |
| 0xFFFFFFFF, 0 (wrap) | fresh | fresh |
| k, k+2 (one sample skipped) | fresh | **1 rejected frame**, then fresh: rides through (2-frame confirmation) |
| k, 0 (sensor reset) or k, k−5 (backward jump) | fresh | **1 rejected frame**, then fresh |
| k, k+1, j (old sample, j < k), k+2 | fresh | **2 rejected frames** (j fails, then k+2 ≠ j+1): fault **confirmed**. Conservative: the interface delivered data out of order |

**Impact analysis** (done before changing anything):

| Item | Impact | Action |
|---|---|---|
| Hazards / FHA | None new. Out-of-order data is now rejected instead of used (HAZ-02, HAZ-03 exposure reduced). Cost: an out-of-order sample now confirms a fault (availability, HAZ-01 via an avoidable mode change). | None |
| FMEA | FM-02a detection wording; R-03 (stuck value with live counter) unchanged. | FMEA rev. 4 |
| CONOPS | IF-02/IF-03 contract, sample age, start-up. | CONOPS rev. 5 |
| TBD register | `TBD-freshness-mechanism` value. | Updated |
| Code | `is_fresh` (validation.cpp): `seq != last` → `seq == last + 1` (mod 2³²). Same two conditions, so the decision structure is unchanged. | Changed |
| Unit tests | **Predicted to fail:** TC_008 only (it feeds 7 then 0xFFFFFFFF, and 0 then 5, which were "different, so fresh" and are now not +1). Every other unit test, the analysis tests and the simulator advance counters by exactly 1. | TC_008 updated; new tests for skip, backward jump, reset and out-of-order at LLR and PCF level |
| Closed-loop tests | **Predicted:** 15/15 pass with identical measurements; the simulator increments by 1 and F2 freezes the counter. | None |
| Coverage | **Predicted:** unchanged counts (same statements and decisions). | Re-measure |
| Trace | New tests add links; **predicted** 64/64, 0 gaps. | Re-run |

**Re-verification (results):**

| Check | Predicted | Result |
|---|---|---|
| Unit tests before updating them | TC_008 fails, nothing else | **Exactly as predicted:** 1 failure, TC_008, at its two non-consecutive steps (7 → 0xFFFFFFFF, 0 → 5). 57/58 otherwise pass |
| Closed loop before updating tests | 15/15, identical | 15/15 |
| Unit tests after updating to the changed LLR | — | TC_008 rewritten (repeat, step, rejection-then-resync, wrap). New: TC_049 (LLR-004: skip, backward, reset, re-sync), TC_050 (PCF: one skipped counter rides through in Normal; an out-of-order old sample confirms the fault → Fallback, source pitch attitude). 50/50 TC (60/60 ctest) |
| Clean reproduce | exit 0 | exit 0. Closed loop 15/15 with identical measurements; cppcheck clean; trace tool self-tests 7/7 |
| Coverage (TC_ only) | Unchanged counts | **Prediction wrong on statements:** 120/120 (was 119/119), because the wrapped `next_seq` is a new statement. Decisions 30/30, branches 74/74, functions 22/22 unchanged. MC/DC (GCC 15, local) 74/74 |
| Trace | 64/64, 0 gaps | 64/64, 0 gaps; 61 requirement-based tests, 71 results read |

**Result:** the freshness check now enforces the written contract. A repeated, skipped,
backward or reset counter is rejected for one frame; one skipped sample rides through;
an old sample delivered out of order confirms a fault. Sample age is recorded as not
applicable while ASM-12 holds. SYS-002, SYS-005, HLR-001, HLR-002 and LLR-004 remain
`draft` pending Ishmael's re-review.

---

## PR-001 — False elevator fault with a rate-limited actuator (problem report)

| Field | Content |
|---|---|
| Date | 2026-12-10 |
| Found by | ER1-08 work (actuator rate limit), before CR-006. Prototype in a scratch copy of the simulator; no committed code involved |
| GitHub issue | [ISHMAEL555/aerovv#1](https://github.com/ISHMAEL555/aerovv/issues/1), label `problem-report`, opened 2026-12-10 with Ishmael's go-ahead |
| Observed | With the sim actuator rate-limited to the datasheet servo speed (6.16–8.06 rad/s, Hitec HS-5087MH 0.17–0.13 s/60°), a **healthy** actuator is declared failed: Fallback mode, fault source elevator, 0.04 s after the step in TP-001 (nominal 5° steps), TP-007 (F6) and TP-011. The lowest rate that avoids it is 14.1 rad/s for TP-001 and 21.9 rad/s for TP-007 |
| Expected | SYS-006 acceptance: "with a healthy actuator anywhere in the allocated range … no elevator fault is declared"; SYS-010: no mode change on saturation alone |
| Requirements | SYS-006, SYS-010, HLR-007, HLR-020, LLR-024 |
| Cause | Design assumption, not a coding error. The expected-position model (CR-003) and the gain sizing (control design R2) assume an actuator with no rate limit. A 5° reference step kicks the command by about 0.33 rad in one frame and demands 15–30 rad/s from the elevator; a real servo slews at about 6–8 rad/s, so the measured position falls more than 0.10 rad behind the model for 4 frames |
| Fix | CR-006: the FSW limits the command rate so that a healthy actuator meeting a new rate allocation never rate-limits |
| Re-verification | See CR-006 |

---

## CR-006 — Elevator command rate limit and actuator rate allocation

| Field | Content |
|---|---|
| Date | 2026-12-10 |
| Raised by | ER1-08 ([register](reviews/external_review_01.md)); fixes PR-001 |
| Reason | The actuator model had no rate limit (ASM-12). Adding a realistic one exposed PR-001. |
| Change | (1) **Actuator rate allocation** (outside the boundary, like the τ allocation): slew rate ≥ R_act = (π/3)/0.17 s = 6.16 rad/s, the slowest rated speed of the reference servo (TBD register §2.4). The sim models it at exactly this lower bound. (2) **FSW command rate limit:** the command may change by at most Δ = 0.03554 rad per frame (3.554 rad/s), in every mode. Δ is derived so that a first-order actuator at either end of the τ allocation, following a command that changes by Δ each frame, never demands more than R_act: peak rate = Δ / (τ (1 − e^(−T/τ))), worst at τ = 0.008176 s (TBD register §2.4). (3) Fallback mode therefore ramps to trim instead of stepping (at most 0.44 s for full travel). |
| Requirements affected | **New:** SYS-015 (command rate limit), HLR-027, LLR-025. **Changed:** SYS-007 (Fallback ramps to trim), LLR-022 (frame order includes the limit). All `draft`. |

**Impact analysis** (done before changing anything):

| Item | Impact | Action |
|---|---|---|
| Hazards / FHA | None new. Removes a false-Fallback path (unnecessary loss of attitude hold, HAZ-01). Slower command response to large steps; attitude-hold performance (SYS-001) must be re-shown. Fallback reaches trim up to 0.44 s later. | None; re-verify SYS-001 |
| FMEA | None. | None |
| CONOPS | ASM-12: actuator rate allocation replaces "no rate limit". Limitation: R_act is a no-load rating; hinge-moment load is not modelled. | CONOPS rev. 6 |
| TBD register | New entries `TBD-actuator-rate`, `TBD-cmd-rate-limit`, derivation §2.4. | Added |
| Control design | Small-signal margins unchanged (the limit is never reached for small signals). Large steps become rate-limited ramps. | Note added (§4b) |
| Code (FSW) | `config.hpp` (`kCmdRateStep`); new `rate_limit` (controller); `Pcf::step` applies it after `compute_command`, before the command is stored and fed to the expected-position model. One new function. | Changed |
| Code (sim, test equipment) | `actuator_rate` and `integrate` take a rate limit; `sim_main` reads optional `actuator_rate` (default R_act). | Changed |
| Unit tests | **Prediction:** all 50 TC pass unchanged (they run near trim or within the limit; TC_044's large reference error is rate-limited, but it only checks that `de_cmd_prev` equals the output and the Degraded value, which ends within one step). New tests for LLR-025 and the PCF ramp. | New TC_051..053 |
| Model validation (MV_) | **Prediction:** 7/7 pass; MV_005 (max \|q\| at full elevator) prints a lower value because the step now slews. | None |
| Analyses (AN_) | **Prediction:** AN_001 and AN_003 pass. **AN_002 fails**, because its harness copies the PCF command path without the new limit and feeds raw full-range steps to a rate-limited actuator. The harness must mirror `Pcf::step` (a test-harness update, not a threshold change). After that, AN_003's detection time increases from 0.04 s, because the command ramps away from a jammed elevator more slowly. | Harness updated |
| Closed-loop tests | **Prediction:** 15/15 pass. Measurements change: TP-001 errors, TP-006 detection time, TP-007 saturation frames, TP-011 max mismatch. TP-007 additionally checks SYS-015 (no command change > Δ) and that the actuator never reaches its rate limit. | TP-007 extended |
| Coverage | One more function; a few more statements; no new decisions (`rate_limit` uses `clamp`). | Re-measure |
| Trace | 3 new requirements; **prediction** 67/67, 0 gaps. | Re-run |

**Re-verification (results):**

| Check | Predicted | Result |
|---|---|---|
| Unit tests before updating tests | 50/50 pass | **As predicted:** 50/50 |
| MV_ before updating tests | 7/7; MV_005 lower | 7/7. **MV_005 prediction wrong:** unchanged (137.8 °/s), because that test sets the elevator position directly with the actuator held stuck, so the slew limit never applies |
| AN_ before updating tests | AN_001, AN_003 pass; AN_002 fails | **As predicted:** AN_002 failed on both checks (healthy mismatch 0.144 rad; 23 frames above threshold), because its harness fed raw commands to the slew-limited actuator |
| Closed loop before updating tests | 15/15 | **As predicted:** 15/15 |
| AN_ after the harness mirrors `Pcf::step` | AN_002 passes; AN_003 slower | AN_002: healthy mismatch **0.0137 rad** (rule 0.027 ≤ 0.10), **0** frames above threshold after a full-range reversal. AN_003: jam detected after **0.07 s** (was 0.04 s); budget > 30 s |
| New tests | — | TC_051, TC_052 (LLR-025), TC_053 (LLR-022: ramp after a large error and into Fallback, then trim held exactly). Closed loop: SYS-015 check on all 15 scenarios. **Test-design error on first run:** the 15 new checks failed because their tolerance (1e-12) was tighter than the log resolution (9 significant digits, about 1e-9 per difference); set to 1e-8 from the log format. FSW unchanged |
| Clean reproduce | exit 0 | exit 0. ctest 63/63 (53 TC + 7 MV + 3 AN); closed loop 30/30; cppcheck clean; trace tool self-tests 7/7 |
| Measurements | change | TP-001 max error after 5 s 0.0108° (was 0.0095°); TP-006 detection 0.07 s; TP-007 15 frames saturated (was 36), recovery error 0.004°; TP-011 largest healthy mismatch 0.0134 rad (was 0.131) |
| Coverage (TC_ only) | +1 function, no new decisions | Statements 123/123, decisions 30/30, branches 74/74, functions **23/23**; MC/DC (GCC 15, local) 74/74 |
| Trace | 67/67, 0 gaps | 67/67, 0 gaps |

**Result:** with the actuator at its slowest allocated slew rate, no healthy run declares
an elevator fault (PR-001 fixed), the command never changes by more than 0.03554 rad per
frame, and the elevator monitor's healthy margin improved from 0.049 to 0.014 rad.
Costs: jam detection 0.04 → 0.07 s; Fallback reaches trim up to 0.44 s after entry. The
actuator allocation rests on a no-load servo rating (limitation). SYS-007, SYS-015,
HLR-027, LLR-022 and LLR-025 are `draft` pending Ishmael's re-review. PR-001 is GitHub issue
[ISHMAEL555/aerovv#1](https://github.com/ISHMAEL555/aerovv/issues/1).

---

## CR-007 — New fault scenarios: actuator fault classes, simultaneous faults, fallback entry, false-alarm check

| Field | Content |
|---|---|
| Date | 2026-12-10 |
| Raised by | External review 01: ER1-19, ER1-21, ER1-22, ER1-04 (false-alarm part) ([register](reviews/external_review_01.md)) |
| Reason | Closed-loop verification covered one actuator fault (a jam at the current position) and one fault at a time. Fallback entry was shown only from a steady 5° climb. Absence of false alarms was checked only per scenario. |
| Change | Verification only; **no flight-software or requirement change.** Simulator (test equipment): three new fault types, `elevator_jam_at` (actuator drives to a given position and jams there), `elevator_runaway` (actuator ignores the command and drives to a stop), `elevator_feedback_bias` (reported position offset; elevator healthy); and several faults per scenario (`"faults": [...]`). New procedures TP-012..TP-015 with 10 scenarios and a false-alarm check run on every scenario. |
| Requirements affected | None changed. New verification evidence for SYS-005, 006, 007, 008, 010, 012, 015 and HLR-010, 011, 013, 017, 027. |

**Predictions** (written before building or running anything):

| Scenario | Prediction |
|---|---|
| TP-012a: jam at trim + 0.20 rad, from steady hold at 5.00 s | Elevator reaches the jam position in about 4 frames at 6.16 rad/s. The miscompare first exceeds 0.10 rad at about 5.02 s; Fallback, source elevator, at about **5.05 s** (±1 frame) |
| TP-012b: jam at trim + 0.05 rad (inside the 0.10 rad band) | **Not detected at onset.** The aircraft pitches down, the controller commands nose-up, and the command moves away from the jam. Expected to be detected **later, within 5 s**. Uncertain: this is the case the threshold cannot see directly |
| TP-012c: runaway to the +45° stop at 5.00 s | Detected like TP-012a, about **5.05 s**. Fallback **cannot recover** a runaway: the elevator stays at the stop, and \|α\| is expected to reach α₀ = 0.47 rad within about 2 s. The test checks detection and annunciation and records the time to hazard |
| TP-012d: position-feedback bias +0.20 rad at 5.00 s (elevator healthy) | The mismatch exceeds 0.10 rad from the first frame: Fallback, source elevator, at exactly **5.03 s**. A nuisance Fallback, as FMEA FM-09 states (the monitor cannot tell which side failed) |
| TP-013a: pitch-rate dropout and attitude invalid, both at 5.00 s | Fallback at 5.01 s, source **pitch attitude** (priority over pitch rate) |
| TP-013b: feedback bias from 4.98 s and pitch-rate dropout at 5.00 s (both confirmed at 5.01 s) | Fallback at 5.01 s, source **elevator** (priority over pitch rate) |
| TP-013c: pitch-rate dropout at 5.00 s, attitude invalid at 8.00 s | Degraded at 5.01 s (source pitch rate), then Fallback at 8.01 s (source pitch attitude) |
| TP-013d: attitude invalid at 5.00 s, pitch-rate dropout at 8.00 s | Fallback at 5.01 s, source pitch attitude, **unchanged** after 8.00 s (latched) |
| TP-014: attitude invalid at 2.05 s, during the ±5° step transient (high pitch rate, command off trim) | Fallback at 2.06 s. The command ramps to trim by at most 0.03554 rad per frame, then equals trim exactly. \|α\| stays below α₀ for the 10 s after entry |
| TP-015: false-alarm check on all 25 scenarios | Before the first injected fault (or for the whole run when there is none), the mode stays Normal and the source None in every scenario |
| Existing tests | 30/30 still pass. The SYS-015 rate check is extended to the 10 new scenarios and passes; for runaway and jam the elevator moves at the actuator's rate limit, which the check allows |
| Unit tests, coverage | Unchanged (no flight-software change): 63/63 ctest; coverage 123/123, 30/30, 74/74, 23/23 |
| Trace | 67/67, 0 gaps; more closed-loop tests per requirement |

**Re-verification (results)**, from `rm -rf build && ./tools/reproduce.sh` (exit 0):

| Scenario | Predicted | Result |
|---|---|---|
| TP-012a jam at trim + 0.20 rad | about 5.05 s | **As predicted:** 0.05 s. Pitch change −15.8° in the first second; the elevator stays jammed |
| TP-012b jam inside the band | not at onset; within 5 s | **Within the prediction, sooner than expected:** 0.16 s, because the controller commands away from the jam as the aircraft pitches down |
| TP-012c runaway | detected at about 5.05 s; \|α\| reaches 0.47 rad within about 2 s | **Detection as predicted** (0.05 s). **Hazard prediction wrong:** \|α\| peaks at 0.27 rad, never reaching the stall criterion, but the aircraft pitches down **68° in the first second**. The hazard is a dive, and the α-based measure misses it (finding 11). The test now records pitch change instead of time to α₀ |
| TP-012d feedback bias | Fallback at exactly 5.03 s | **As predicted** |
| TP-013a–d | prioritised sources; latched | **As predicted**, all four exactly |
| TP-014 | Fallback on the 2nd frame; ramp, then trim exactly; \|α\| < 0.47 rad | **As predicted**, after a **test-design correction:** the first timing (fault at 2.05 s) entered Fallback at only 8 °/s, which is not "high pitch rate". Re-timed from TP-001: entry at the 31 °/s peak (+5° step), trim in 4 frames, \|α\| ≤ 0.105 rad; entry 0.249 rad off trim (−5° step), trim in 7 frames (finding 12) |
| TP-015 | no false alarm in any of 25 scenarios | **As predicted:** 25/25 |
| Existing tests and SYS-015 rate check | pass | 75/75 closed-loop cases (was 30) |
| Unit tests, coverage | unchanged | 63/63 ctest; 123/123, 30/30, 74/74, 23/23 |
| Trace | 67/67, 0 gaps | 67/67, 0 gaps; 17 closed-loop test functions, 80 results read |

**Safety analysis impact (from the results):** new FMEA residual risk **R-04**: a jam away
from trim or a runaway is detected but cannot be recovered by the PCF, because Fallback
cannot move the elevator. Mitigation belongs outside the boundary (servo power cut-off,
clutch, redundant surface, pilot procedure). FMEA rev. 5; report §3, §7, §9 and §10
updated.

**Result:** every new fault class behaves as SYS-006 and HLR-013 require. The new
scenarios found one consequence the earlier analyses could not show (R-04) and one
weakness in the hazard measure used by AN_001/AN_003 (finding 11).

---

## CR-008 — SYS-006 rewritten: actuator fault classes and detection latency; new false-alarm requirement SYS-016

| Field | Content |
|---|---|
| Date | 2026-12-10 |
| Raised by | External review 01: ER1-13, ER1-04 (detection part) ([register](reviews/external_review_01.md)) |
| Reason | SYS-006 stated the monitor mechanism but not which actuator faults it covers, how fast, or which it cannot see. Its acceptance mixed detection with a false-alarm criterion (two requirements in one). CR-007 measured all of these. |
| Change | (1) **SYS-006** keeps the mechanism (0.10 rad, 4 frames). Its rationale lists the covered fault classes (jam, runaway, position-feedback error) and the uncovered ones (jam inside the band while commands stay near it; feedback error ≤ 0.10 rad; recovery from jam or runaway, R-04). Its acceptance gives a latency bound per class. (2) **New SYS-016:** no elevator fault while the actuator performs within its allocation and the feedback is correct, the false-alarm criterion split out of SYS-006. (3) No flight-software change. |
| Requirements affected | SYS-006 (rationale, acceptance, validation); **new SYS-016**; HLR-007, HLR-020, HLR-027 gain parent SYS-016. All `draft`. |

**Latency bound** (derivation, for the SYS-006 acceptance): from steady flight, a runaway
or a jam at a position more than 0.10 rad from the expected position moves the elevator
at least R_act·T = 6.16 × 0.01 = 0.0616 rad per frame (CR-006 allocation), while the
expected position stays near the steady command. The mismatch exceeds 0.10 rad by the 2nd
frame after onset (0.123 rad), and the 4-frame persistence confirms 3 frames later:
**≤ 0.05 s after onset.** A position-feedback error of more than 0.10 rad appears in the
onset frame and is confirmed on the 4th frame: **0.03 s.** A jam at the current position
or inside the band is confirmed only when the commands move the expected position more
than 0.10 rad away; that latency depends on the commands and has no bound.

**Impact analysis** (done before changing anything):

| Item | Impact | Action |
|---|---|---|
| Hazards / FHA / FMEA | None new. SYS-016 traces to HAZ-01 (a false Fallback loses attitude hold). R-04 named in the SYS-006 rationale. | None |
| Code | None. | None |
| Tests | TP-012: add the latency bound (≤ 0.05 s for jam outside the band and runaway). Retag "no false alarm" tests to SYS-016: TP-007 saturation, TP-011, TP-015. | Updated |
| Procedures | TP-006, TP-007, TP-011, TP-012, TP-015 requirement lists. | Updated |
| Trace | **Prediction:** after adding SYS-016 but **before** retagging tests, the trace tool **fails** (exit 1) with SYS-016 unverified, because the CI gate works. After retagging: 68/68, 0 gaps. | Re-run at both points |
| Closed loop / unit | **Prediction:** all pass unchanged (75/75, 63/63); TP-012's new latency assertions pass at the measured 0.05 s | Re-run |
| Coverage | Unchanged. | Re-measure |

**Re-verification (results):**

| Check | Predicted | Result |
|---|---|---|
| Trace after adding SYS-016, before retagging tests | exit 1, SYS-016 unverified | **As predicted:** exit 1, `GAP C6 SYS-016 has no passing test`, 67/68. The CI gate rejects a requirement without evidence |
| Trace after retagging (TP-007, TP-011, TP-015 → SYS-016) | 68/68 | 68/68, 0 gaps |
| TP-012 latency assertions | pass at 0.05 s and 0.03 s | Pass: jam outside the band 0.05 s, runaway 0.05 s, feedback error 0.03 s; all at the derived bound |
| Clean reproduce | exit 0, all pass | exit 0: ctest 63/63, closed loop 75/75, cppcheck clean, tool self-tests 7/7 |
| Coverage | unchanged | 123/123, 30/30, 74/74, 23/23 |

**Result:** SYS-006 now states the fault classes it covers and does not cover, with a
derived latency bound per class, and the false-alarm criterion is its own requirement
(SYS-016) with its own evidence. Note: the runaway and off-band jam measured exactly at
the 0.05 s bound, with no margin, because the bound is the same calculation the
simulator performs. A slower real actuator than the allocation would exceed it, which
is why the allocation is a requirement on the actuator. SYS-006, SYS-016 and the three
HLRs are `draft` pending Ishmael's re-review.
