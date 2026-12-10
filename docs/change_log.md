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
