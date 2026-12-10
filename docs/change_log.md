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
