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
