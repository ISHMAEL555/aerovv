# MC/DC example — `accept_q` (LLR-005)

| Item | Value |
|---|---|
| Phase | 7 |
| Purpose | Demonstrate modified condition/decision coverage (MC/DC), a DO-178C **Level A** objective that goes beyond this project's Level B-style target (see [PSAC](../plans/PSAC.md)) |
| Baseline | Commit before CR-003 (the decision analysed here is unchanged by CR-003) |
| Status | Self-reviewed by Claude; Ishmael review pending |

## 1. The decision

```cpp
// src/fsw/validation.cpp — Implements: LLR-005
const bool fresh = is_fresh(state, sample.seq);   // always evaluated (LLR-005)
return sample.valid && is_finite(sample.value) && q_in_range(sample.value) && fresh;
```

One decision with four conditions: **A** = `valid`, **B** = `is_finite`,
**C** = `q_in_range`, **D** = `fresh`.

**What the coverage levels need:**
- **Decision coverage (Level B)** needs the decision to come out both true and false.
  Two tests can do that.
- **MC/DC (Level A)** needs every condition to be shown to **independently** change the
  outcome. For each condition there must be two test vectors in which only that
  condition changes and the outcome changes with it. For an AND of N conditions this
  takes at least N + 1 = **5** vectors.

## 2. The problem: coupled conditions

B and C are **coupled**: any non-finite value (NaN or ±inf) also fails the range check,
because comparisons with NaN are false and ±inf is outside ±4.3633. So there is **no**
input with B = false and C = true. "Unique-cause" MC/DC, which changes only B while
holding C fixed, is therefore **impossible** for condition B.

**The way out is masking MC/DC.** C++ `&&` evaluates left to right and stops at the first
false operand (short-circuit). When B is false, C is **never evaluated**, so its value
cannot affect the outcome: it is *masked*. Masking MC/DC accepts a pair in which the
other conditions are either unchanged or masked. This is the form that
certification-authority guidance accepts for short-circuit languages (e.g. CAST-6 and
DO-248C discussion papers on MC/DC). It is also what GCC's `-fcondition-coverage`
measures.

## 3. Test vectors (all from the existing requirement-based tests)

| # | Test | Input | A valid | B finite | C in range | D fresh | Outcome |
|---|---|---|---|---|---|---|---|
| V1 | TC_009 | q = 0.1, flag true, seq 1 (first) | T | T | T | T | **T** |
| V2 | TC_010 | q = 0.1, flag **false**, seq 1 (first) | **F** | (masked) | (masked) | T | **F** |
| V3 | TC_010 | q = **NaN**, flag true, new seq | T | **F** | (masked) | T | **F** |
| V4 | TC_010 | q = **4.3633** (full scale), flag true, new seq | T | T | **F** | T | **F** |
| V5 | TC_010 | q = 0.1, flag true, **repeated** seq | T | T | T | **F** | **F** |

**Independence pairs:**

| Condition | Pair | Other conditions | Shown |
|---|---|---|---|
| A | V1 / V2 | D unchanged; B, C masked in V2 | ✔ |
| B | V1 / V3 | A, D unchanged; C masked in V3 | ✔ (masking MC/DC) |
| C | V1 / V4 | A, B, D unchanged | ✔ (unique cause) |
| D | V1 / V5 | A, B, C unchanged | ✔ (unique cause) |

**MC/DC is achieved for this decision with 5 vectors, the minimum for 4 conditions.**

**Why D is a separate statement.** It isn't written as the last `&&` operand calling
`is_fresh` directly. If it were, short-circuiting would skip the freshness update
whenever an earlier condition failed, and a later good sample could then be judged
stale. LLR-005 requires `is_fresh` to run every time. Evaluating it first keeps that
side effect out of the decision, so the decision has no side effects, which is also
what MC/DC analysis assumes.

## 4. Tool measurement (whole of `src/fsw`)

GCC 15 `-fcondition-coverage` (masking MC/DC), first run with the 46 requirement-based
tests TC_001..046. Re-measured 2026-12-14 on commit `5c542ee` with all 53 `TC_` tests
(after CR-003..CR-006); every file gave the same result:

| File | Condition outcomes covered |
|---|---|
| controller.cpp | 12/12 (100 %) |
| display_out.cpp | 4/4 (100 %) |
| mode_manager.cpp | 16/16 (100 %) |
| monitor.cpp | 6/6 (100 %) |
| pcf.cpp | 2/2 (100 %) |
| validation.cpp | 34/34 (100 %) |

How to reproduce (needs GCC ≥ 14):

```bash
cmake -S . -B build/mcdc -DCMAKE_CXX_FLAGS="-fcondition-coverage --coverage -O0" -DCMAKE_EXE_LINKER_FLAGS="--coverage"
cmake --build build/mcdc --target unit_tests && ./build/mcdc/tests/unit/unit_tests --gtest_filter='*.TC_*'
cd build/mcdc/src/fsw/CMakeFiles/aerovv_fsw.dir && gcov --conditions -n -o . *.gcda
```

**Caveats:**
- The tool is not qualified.
- CI uses Ubuntu 24.04's GCC 13, which has no `-fcondition-coverage`, so this
  measurement is a local demonstration and not a CI gate.
- The hand analysis in §3 is the primary evidence for the example decision.
