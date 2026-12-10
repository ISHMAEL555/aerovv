# Software Verification Plan (SVP) — one page

> DO-178C-style verification plan for the Level B-style software item `src/fsw`
> ([PSAC](PSAC.md)). Portfolio level; no compliance claimed.

| Item | Content |
|---|---|
| **Verification methods** | **Review:** requirements checklist (`docs/reviews/requirements_checklist.md`) and code inspection checklist. **Analysis:** coverage gap analysis, fault time budget (TBD register §2.3), static analysis (cppcheck). **Test:** unit tests (LLR level, GoogleTest) and closed-loop tests (HLR/SYS level, pytest driving the C++ sim). |
| **Test levels** | **Unit:** each LLR is tested in isolation against its functions. **Software integration:** `Pcf::step` tests exercise the frame order (LLR-021..023). **Closed loop:** fault scenarios F1–F7 and normal performance, against SYS/HLR acceptance criteria, each with a written procedure `docs/test_procedures/TP-nnn.md`. |
| **Normal-range tests** | Inputs inside the valid ranges and the expected modes; at least one per LLR. Name: `TC_nnn_Normal_<name>`. |
| **Robustness tests** | Boundary values, just outside a boundary, NaN, ±inf, repeated sequence counter, counter wrap, saturation, and fault combinations. At least one per LLR. Name: `TC_nnn_Robustness_<name>`. |
| **Expected results** | Taken from the requirement text and its acceptance criterion, never from running the code. |
| **Structural coverage** | Statement and decision coverage of `src/fsw`, measured by gcovr on the unit plus integration tests (Level B). Every uncovered statement or decision is either tested or justified in the gap analysis (Phase 7). One MC/DC example is done as a demonstration (a Level A objective). |
| **Requirements coverage** | Every LLR has a normal and a robustness test; every HLR and SYS requirement has a closed-loop test or a documented verification by analysis or inspection. Checked by `tools/trace_matrix.py`, which fails the build if any requirement lacks evidence or any test lacks a requirement. |
| **Pass/fail** | A test passes only if every check in it passes. Closed-loop thresholds come from the requirement (e.g. ±0.008727 rad within 5 s, SYS-001). |
| **Failures** | A failure caused by a real defect becomes a GitHub issue labelled `problem-report` (PR-nnn): observed, expected, requirement IDs, fix, re-verification. A failure in the test itself is fixed and noted in the phase log. |
| **Regression** | CI runs the full build, unit tests, closed-loop tests, coverage and trace matrix on every push. A change request (CR-nnn) lists the affected tests, which are re-run. |
| **Independence** | **Not achieved.** One person writes and verifies (PSAC gap 1). Mitigated only partly, by tests written from requirements before results are seen. |
| **Environment** | Host PC (x86-64 Linux, GCC 15.2). The same code and tests run in CI on ubuntu-24.04. |
