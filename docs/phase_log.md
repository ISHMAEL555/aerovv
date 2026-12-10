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
