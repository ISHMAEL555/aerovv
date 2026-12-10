# Requirements review checklist — Phase 2

| Item | Value |
|---|---|
| Scope | `requirements/system.yaml` (rev. after CR-001), `hlr.yaml`, `llr.yaml` |
| Date | 2026-12-10 |
| Reviewer | Claude (self-review). **Independent review by Ishmael pending.** |
| Result | **Passed**, after 2 findings (affecting 9 requirements) were fixed (§3) |

## 1. Checklist

| # | Check | Method | Result |
|---|---|---|---|
| C1 | Each requirement has exactly one "shall" | Script | Pass (after fix F-01) |
| C2 | All fields present; SYS also has `validation` | Script | Pass |
| C3 | IDs unique; every parent ID exists | Script | Pass |
| C4 | Every SYS has at least one HLR; every HLR has at least one LLR | Script | Pass: 14 SYS → 26 HLR → 23 LLR |
| C5 | Every non-derived HLR/LLR has a parent | Script | Pass |
| C6 | Every derived requirement has a rationale and a safety review (§2) | Script + review | Pass (after fix F-02) |
| C7 | Verifiable: each has an acceptance criterion that a test or analysis can decide | Review | Pass |
| C8 | Unambiguous: units given, bounds stated as inclusive or exclusive, sign conventions referenced | Review | Pass. Inclusive/exclusive is stated for every range (LLR-002 exclusive, LLR-003 inclusive, LLR-010 "> threshold") |
| C9 | Consistent: no two requirements conflict | Review | Pass. Display latch (HLR-024) vs SYS-014: SYS-014 applies "when pitch attitude is valid", and after a confirmed fault the PCF treats attitude as invalid for the rest of the flight. Recorded as an interpretation |
| C10 | Every number is sourced, derived, or `TBD-` and listed in the TBD register | Review + grep | Pass. Open TBDs: kp, ki, kq, kp-degraded, degraded-cmd-limit, degraded-tolerance, miscompare-threshold, miscompare-time |
| C11 | HLRs say *what*, LLRs say *how* (an implementable function) | Review | Pass. Every LLR names one function in `allocation` |
| C12 | Robustness is addressed: NaN, ±inf, boundaries, stale data, counter wrap | Review | Pass: LLR-001..006, LLR-010 |
| C13 | Hazard trace preserved: every HAZ has a SYS (Phase 1 check re-run) | Script | Pass |

Script output (abbreviated):

```
SYS 14  HLR 26 (derived 6)  LLR 23 (derived 1)
derived HLR: HLR-003, HLR-004, HLR-008, HLR-019, HLR-024, HLR-026
RESULT: PASS
```

## 2. Derived requirements: safety review

Derived requirements do not come from a SYS requirement, so the safety analysis never
looked at them. Each one is checked here for whether it adds a new failure condition or
changes an existing one.

| ID | Summary | New hazard? | Assessment |
|---|---|---|---|
| HLR-003 | Hold last accepted sensor value; initial q = 0, θ = θ_trim | No | The hold lasts at most 1 frame before confirmation (N_confirm = 2). Its effect is bounded by the Phase 4 time-budget analysis. Affects the exposure to HAZ-02 and HAZ-03, not their severity |
| HLR-004 | Hold last valid reference; initial θ_trim (D6) | No | Holding a commanded attitude is no worse than the command. **Note:** a reference that stays corrupt is not annunciated. Acceptable because the reference source is outside the boundary and responsible for its own monitoring |
| HLR-008 | Start in Normal | No | A bad sensor at start-up is confirmed within 2 frames |
| HLR-019 | Anti-windup | No | Reduces HAZ-05 exposure after saturation |
| HLR-024 | Display stays removed after a confirmed attitude fault | No | Reduces HAZ-06 exposure. It costs display availability (HAZ-07, Major), which is the intended trade |
| HLR-026 | Frame order | No | It is the basis for the latency claims; verified by integration tests |
| LLR-023 | de_cmd_prev = DE_TRIM at reset | No | Assumes the actuator starts at trim. If it does not, the first frames may count a miscompare. Bounded by the persistence count; checked in closed-loop start-up |

## 3. Findings

| # | Finding | Fix |
|---|---|---|
| F-01 | LLR-004, 005, 006, 009, 016, 018, 020 and 021 each had two "shall"s | Reworded to one "shall" each |
| F-02 | LLR-023 contains a design decision (de_cmd_prev = DE_TRIM) but was marked not derived | Marked `derived: true`, with rationale |

## 4. Sign-off

| Role | Name | Date | Result |
|---|---|---|---|
| Author / self-review | Claude | 2026-12-10 | Passed |
| Independent review | Ishmael | — | Pending |
