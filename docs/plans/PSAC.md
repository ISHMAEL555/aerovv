# Plan for Software Aspects of Certification (PSAC) — one page

> Portfolio-level, DO-178C-style plan. It does not claim compliance (see README
> disclaimer). There is no certification authority, and nothing here is "approved".

| Item | Content |
|---|---|
| **System** | Pitch Control Function (PCF) for a small fixed-wing UAV in cruise ([CONOPS](../conops.md)). Software-in-the-loop on a host PC only. |
| **Software item** | `src/fsw`: validation, monitor, mode_manager, controller, display_out, pcf (frame executive). One executable, no partitioning, 100 Hz frame. |
| **Software level** | **Level B-style.** The FHA gives FDAL B for both functions (worst condition Hazardous, under ASM-13). With no partitioning, the whole item takes IDAL B ([FHA](../safety/FHA.md) §4). |
| **Life cycle** | Phases 0–9 ([standards.md](standards.md)): CONOPS → safety → requirements (SYS/HLR/LLR) → models → code → unit tests → closed-loop tests → coverage and change control → trace and CI → report. Transition criterion for each phase = the exit criterion in [standards.md](standards.md), recorded in [phase_log.md](../phase_log.md). |
| **Life-cycle data** | Requirements: `requirements/*.yaml`. Design: LLRs and code. Code: `src/fsw`. Verification: [SVP](SVP.md), test procedures, unit/closed-loop results (JUnit XML), coverage, `docs/reviews/`. Trace: `tools/trace_matrix.py` output. Change control: [change_log.md](../change_log.md) and GitHub problem reports. Configuration: git (each commit is a baseline); CI rebuilds everything from a clean checkout. |
| **Standards** | Requirements: one "shall", atomic, verifiable (ISO/IEC/IEEE 29148 style; checklist in `docs/reviews/`). Code: flight-software coding standard in [standards.md](standards.md) (MISRA-inspired subset). Values: all floating point is `double` (decision D5). |
| **Development environment** | GCC 15.2 (`-Wall -Wextra -Wpedantic -Werror` for `src/fsw`), CMake ≥ 3.25, Ubuntu 24.04 in CI. |
| **Tool qualification** (DO-330 considerations) | **Compiler:** not qualified; its output is verified by testing the executable. **GoogleTest, pytest:** test harnesses; their results are checked by the reviewer. **gcovr** (coverage) and **trace_matrix.py** (trace and completeness): these automate verification activities whose output is not otherwise checked. Under DO-178C that makes them Criteria 3 tools, needing TQL-5 qualification. **Not done; recorded as a gap.** |
| **Numerical environment** | `double` on x86-64. A port to a target with only single-precision hardware would need a numerical re-analysis (decision D5). |
| **Additional considerations** | No previously developed software in `src/fsw`. No dynamic memory after initialisation, no exceptions, no RTTI, no recursion. |
| **Known gaps against real Level B** | (1) No independence: one person develops and verifies. (2) No tool qualification. (3) No target hardware, so no hardware/software integration or timing on a target. (4) Self-review only, recorded as such. (5) No certification liaison. |
| **Owner** | Ishmael (all roles). Claude Code used as a development aid; every artifact is reviewed by the owner. |
