# Defence sheet — AeroV&V

One page to prepare for an interview about this project. Every number here is reproduced
by `./tools/reproduce.sh`.

## 60-second pitch

"I built a pitch-attitude controller with fault monitoring for a small UAV, but the
controller is deliberately simple — the product is the assurance chain.
- I started from a concept of operations and a functional hazard assessment: 8 failure
  conditions, classified with EASA's RPAS severity definitions, giving DAL B.
- I wrote 14 system, 26 high-level and 24 low-level requirements, where every number is
  derived, sourced or analysed.
- I implemented the flight software to a MISRA-style subset.
- I verified it three ways: 50 requirement-based unit tests with 100 % statement,
  decision and MC/DC coverage; 25 closed-loop fault-injection scenarios against a
  simulator I first validated against a hand derivation; and analyses that justify
  every monitor constant.
- A trace tool links hazard to test result and fails CI on any gap.
- I took one real weakness — found by my own analysis — through change control, and I
  quantified the one fault I can't detect."

## Key numbers

| Item | Value |
|---|---|
| Trim / short period | α = 3.06°, δe = −7.69°; ω_n = 10.78 rad/s, ζ = 0.436 |
| Simulator vs hand calculation | ω_d 0.0006 %, ζ 0.03 %, gains < 0.07 % (tolerance 0.5 %) |
| Frame rate | 100 Hz (half-frame hold lag ≤ 5° at ω_n needs ≥ 61.8 Hz) |
| Margins (discrete loop + actuator) | Normal 26.9 dB / 59.5°; Degraded 26.8 dB / 94.4° |
| Attitude hold | ±0.5° within 5 s (MIL-DTL-9490E); achieved 1.48 s |
| Fault confirmation | 2 frames; display removal same frame; mode, command and display change in one frame |
| Elevator monitor | 0.10 rad / 4 frames vs expected position; runaway or off-band jam ≤ 0.05 s, feedback error 0.03 s (SYS-006); jam at the current position 0.07 s; healthy margin 0.014 rad vs 0.10 (SYS-016) |
| Requirements / tests | 16 SYS, 27 HLR, 25 LLR; 53 TC, 75 closed-loop cases, 7 MV, 3 AN, 7 tool tests |
| Coverage (TC_ only) | Statements 123/123, decisions 30/30, MC/DC outcomes 74/74 |
| Trace | 68/68 verified, 0 gaps; 11/11 failure modes dispositioned (fault-mode matrix, C9) |

## Tough questions — short answers

1. **Why DAL B, not A?**
   Severity depends on exposure. Under an operational limitation (sparsely populated
   areas, no flight over people), loss of the aircraft is "Hazardous" per EASA's RPAS
   definitions. I recorded the limitation as safety-relevant: remove it and it's
   Catastrophic, DAL A.
2. **Validation vs verification?**
   Validation: are these the right requirements? Each SYS has a validation entry tracing
   it to a hazard or failure mode. Verification: does the product meet them? Tests,
   analysis, coverage.
3. **Where do your numbers come from?**
   A TBD register: sourced (MIL-DTL-9490E, the airframe's source code, the MPU-6000
   datasheet), derived (frame rate, trim), or analysed (monitor constants). No open
   TBDs.
4. **How do you trust your simulator?**
   I validated it against my hand derivation before any flight code existed, with a
   tolerance derived from the expected numerical error. Its first failure turned out to
   be my test design, which I proved by experiment before changing anything.
5. **Why does a fault take 2 frames to confirm?**
   Bad samples are rejected immediately and the last good value is held. The 2 frames
   only decide the mode change: one glitch mustn't cost the control law. Time-to-hazard
   analysis shows a large margin.
6. **What can't you detect?**
   Slow attitude drift (measured: 5° unannunciated error), gyro bias, and a stuck gyro
   with a live counter. All recorded as residual risks, each with the architectural fix
   (a second dissimilar source).
7. **Explain MC/DC on a coupled condition.**
   NaN fails both "finite" and "in range", so unique-cause pairs are impossible; with
   short-circuit `&&` the masked condition is never evaluated, so masking MC/DC applies.
   4 conditions, 5 vectors.
8. **Walk through a change.**
   CR-003: impact analysis first (8 requirements, 1 new, code, analysis, tests,
   procedures, an actuator allocation), predicted 2 failing tests, exactly 2 failed,
   updated them to the requirement text, re-verified everything. Threshold 20.6° → 5.7°.
9. **Is your trace tool trustworthy?**
   It's unqualified, which I list as a gap. I wrote tests that plant one gap of each kind
   and require the tool to fail. A tool that can only say PASS proves nothing.
10. **What would a real programme add?**
    Independence, tool qualification, target hardware and timing, quantitative safety
    (fault trees with failure rates), configuration audits, and authority involvement.

## Weaknesses to own, not hide

- **Self-review only from Phase 2 on.** There was no independent reviewer.
- **The models have limits.** No phugoid, noise-free attitude sensor, no actuator rate
  limit, calm air.
- **Some judgements stand on their own.** The Class I treatment of a UAV, the
  allocation budgets (5° and 10° of phase) and the margin factors (×2) are judgements,
  each written down as one.
- **Not every source could be read.** The MIL-F-8785C damping table and the FAA AC text
  weren't accessible, so I didn't cite them for numbers.
