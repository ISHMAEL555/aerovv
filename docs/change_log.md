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
