# Attitude/rate consistency study (external review 01, ER1-11)

| Item | Value |
|---|---|
| Type | Analysis only. No monitor is implemented; no requirement or flight-software change |
| Tool | `tools/consistency_study.py`, run by `tools/reproduce.sh` and CI; output `build/analysis/consistency_study.md` |
| Inputs | The 32 closed-loop logs (`build/closed_loop/*.csv`) and their scenario files |
| Date | 2026-12-10 |
| Status | Self-reviewed by Claude; Ishmael review pending |

## 1. Question

Three sensor failures are accepted by every check the PCF has, because each sample is
valid, finite, in range and fresh:
- R-01: slow attitude drift (F7);
- R-02: gyro bias or scale error, including a reversed polarity, which drives a sustained
  ±15° pitch oscillation (TP-016);
- R-03: gyro value stuck with a live counter.

Can a comparison of the two sensors against each other see them, how fast, and at what
cost?

## 2. Method

Wings level (ASM-05), the pitch kinematics give θ̇ = q. Over a window of W seconds:

  r(k) = [θ_meas(k) − θ_meas(k − W/T)] − T · trapezoid(q_meas over the same window)

For perfect sensors r = 0, apart from gyro noise and integration error.

- **Offline:** r is computed from the recorded logs. That is valid up to the moment of
  detection, because the flight software behaves the same until then.
- **Threshold**, per window, by the AN_002 rule: 2 × the largest healthy |r| over every
  frame of every scenario whose whole window lies before the first injected fault.
- **Detection:** the first frame at or after onset with |r| above the threshold.
- Windows of 0.5, 1, 2 and 5 s are compared; the study does not choose one.

## 3. Results

From the run of 2026-12-10 (regenerated on every `reproduce.sh`):

| Window W (s) | Largest healthy \|r\| (°) | Threshold (°) | Smallest detectable bias (°/s) |
|---|---|---|---|
| 0.5 | 0.034 | 0.068 | 0.136 |
| 1 | 0.042 | 0.084 | 0.084 |
| 2 | 0.056 | 0.113 | 0.056 |
| 5 | 0.069 | 0.138 | 0.028 |

Detection time after onset (s); n/a = the fault starts before the first full window:

| Fault | W = 0.5 | W = 1 | W = 2 | W = 5 |
|---|---|---|---|---|
| Gyro bias 1 °/s (R-02) | 0.08 | 0.10 | 0.11 | 0.12 |
| Gyro polarity reversed (R-02) | 2.89 | 2.71 | 2.90 | 2.90 |
| Gyro stuck in hold (R-03), frozen at 0.20 °/s | 0.28 | 0.34 | 0.42 | 0.43 |
| Gyro stuck at 22 °/s (R-03) | 0.03 | 0.03 | 0.03 | n/a |
| Attitude bias 5° | 0.00 | 0.00 | 0.00 | 0.00 |
| Attitude drift 0.083 °/s, F7 (R-01) | 14.05 * | 1.00 * | 1.31 | 1.94 |

\* Not a reliable detection. At W = 0.5 s the drift adds only 0.042° to r against a
0.068° threshold, so the 14 s "detection" is noise lining up. At W = 1 s the drift
signal (0.083°) equals the threshold (0.084°).

## 4. Findings

1. **Every one of the three residual risks is visible to this check**, with a window of
   2 s or more: R-01 within 1.3–1.9 s, R-02 within 0.1 s for a 1 °/s bias and 2.9 s for
   a reversed polarity, and R-03 within 0.4 s.
2. **The reversed polarity takes about 2.8 s** at any window, because the residual is
   −2∫q and the oscillation starts from noise. That is the time it takes to grow, not a
   window effect.
3. **A stuck gyro is seen in hold only if its frozen value exceeds threshold / W.** This
   run froze at 0.20 °/s (a noise sample), above the 0.06–0.08 °/s needed. With gyro
   noise σ = 0.13 °/s, roughly half of all freezes would land below it and stay unseen
   until the aircraft manoeuvres; then r grows at once.
4. **Window trade-off:** a longer window sees smaller biases and slower drifts, but reacts
   more slowly and is blind for W seconds after start-up. W = 2 s is the shortest window
   that reliably sees F7.

## 5. What the check cannot do

- **No isolation.** r says the two sensors disagree, not which one failed. The two
  possible reactions are not symmetric:
  - entering **Degraded** (attitude only) is right if the gyro failed, but **hazardous if
    the attitude sensor failed**, because Degraded then flies on the bad attitude
    (HAZ-03);
  - entering **Fallback** is safe in both cases, but loses attitude hold for every gyro
    fault.

  Without isolation, Fallback is the only defensible reaction. Isolation would need a
  third source, for example a second attitude sensor or an air-data estimate of flight
  path.
- **Optimistic thresholds.** The simulated attitude sensor is noise-free (no sourced
  value). Real attitude noise adds directly to r and raises every threshold; the numbers
  in §3 are a lower bound.
- **Wings level only.** With bank angle φ, θ̇ = q·cos φ − r·sin φ. A real monitor needs
  roll attitude and yaw rate, which are outside this system's boundary (ASM-05).
- **Deterministic evidence.** The threshold comes from 32 deterministic runs, not from a
  false-alarm rate; that would need randomised runs (ER1-23, rejected as out of scope).

## 6. Recommendation (for a later change request, not done here)

A consistency monitor with W = 2 s, a threshold set from real attitude-sensor noise data,
and a 4-frame persistence, reacting by entering Fallback, would close R-01, R-02
(including the reversed polarity) and most of R-03. It needs: a sourced attitude-sensor
noise value, new SYS/HLR/LLR, a decision on the reaction (Fallback, given no isolation),
and false-alarm evidence across the envelope. The decision is Ishmael's.
