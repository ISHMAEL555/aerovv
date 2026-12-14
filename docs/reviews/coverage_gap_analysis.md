# Structural coverage analysis and gap analysis — `src/fsw`

| Item | Value |
|---|---|
| Phase | 7 (updated after CR-003, §5, and after CR-004..CR-006, §6) |
| Tests credited | Requirement-based tests only: unit and integration `TC_nnn` (ctest coverage preset filter `TC_`) |
| Tool | gcovr 8.9 on GCC `--coverage` (not qualified, [PSAC](../plans/PSAC.md) gap 2) |
| Status | Self-reviewed by Claude; Ishmael review pending |

## 1. Results (baseline before CR-003)

| Metric | Covered | Target (Level B) |
|---|---|---|
| Statements | 115/115 (100 %) | 100 % |
| Decisions (gcovr `--decisions`) | 30/30 (100 %) | 100 % |
| Branches | 74/74 (100 %) | (supporting) |
| Condition outcomes, masking MC/DC (GCC `-fcondition-coverage`, demonstration) | 74/74 (100 %) | Level A only |

## 2. Gaps

**None.** No statement, decision or condition outcome is left uncovered. So there is:
- nothing to justify as deactivated code;
- no dead code;
- no need to add tests for coverage.

**Excluded from the measurement** (gcovr options, documented):
- **`--exclude-throw-branches`:** compiler-generated exception paths. The FSW is built
  with `-fno-exceptions`, so these cannot occur.
- **`--exclude-unreachable-branches`:** branches GCC emits on lines with no source-level
  decision.

## 3. Coverage source check

**The first Phase 5 measurement was discarded.** It ran *all* ctest tests, including
model validation (MV) and analyses (AN), which also call flight functions. Coverage
credit may only come from requirement-based tests. The measurement was repeated with
`TC_` tests only, and the result was unchanged at 100 %. The coverage preset is now
filtered, so the mistake cannot recur.

## 4. Data coupling and control coupling (DO-178C, Level B)

**Data coupling.** Components exchange data only through:
- `FswInputs` → validation (held values in `PcfState`);
- validation → monitor (accepted flags) → mode manager (`FaultFlags`);
- mode manager → controller (`Mode`) and display (`Mode`, `FaultSource`);
- controller → monitor in the next frame (`de_cmd_prev`).

**Control coupling.** There is one call path, `Pcf::step`, in a fixed order (LLR-022).
No callbacks, no interrupts, no recursion.

**Verified by:** TC_043 and TC_044 (same-frame reaction; `de_cmd_prev` equals the
previous output), TC_039..046 overall, and the closed-loop tests, which exercise every
mode transition through `step`.

## 5. Re-measurement after CR-003

CR-003 added one function (`expected_position_update`, LLR-024) and one state variable.
It was re-measured from clean counters, using `TC_` tests only (48 tests):

| Metric | Covered |
|---|---|
| Statements | 119/119 (100 %) |
| Decisions | 30/30 (100 %) |
| Branches | 74/74 (100 %) |
| Functions | 22/22 (100 %) |
| Condition outcomes (masking MC/DC, GCC 15) | 74/74 (100 %) |

**Gaps: none.**

## 6. Re-measurement after CR-004..CR-006

CR-004 renamed Safe mode to Fallback, CR-005 added the counter progression check
(LLR-004) and CR-006 the elevator command rate limit (LLR-025); all three changed
`src/fsw`. Re-measured 2026-12-14 on commit `a2409a5`, from a fresh clone with
`./tools/reproduce.sh` (clean counters, `TC_` tests only: 53 tests). The condition
outcomes were measured separately with the [MC/DC example](mcdc_example.md) §4 command.

| Metric | Covered |
|---|---|
| Statements | 123/123 (100 %) |
| Decisions | 30/30 (100 %) |
| Branches | 74/74 (100 %) |
| Functions | 23/23 (100 %) |
| Condition outcomes (masking MC/DC, GCC 15) | 74/74 (100 %) |

**Gaps: none.**
