# Sweep study: actuator time constant, actuator slew rate, sensor latency (ER1-07)

| Item | Value |
|---|---|
| Type | Analysis only; no requirement or flight-software change |
| Tool | `tools/sweep_study.py`, run by `tools/reproduce.sh` and CI; output `build/analysis/sweep_study.md` |
| Profile | TP-011: +5° at 2 s, −5° at 10 s, +30° (saturating) at 18 s, trim at 28 s; unmodified flight software |
| Date | 2026-12-10 |
| Status | Self-reviewed by Claude; Ishmael review pending |

## 1. Question

The envelope (CONOPS §6a) states where the evidence holds. How far outside it do the
two most exposed requirements keep holding?
- **SYS-016:** no false elevator fault with a healthy actuator.
- **SYS-001:** attitude hold within ±0.5°, 5 s after a 5° step.

## 2. Method

One parameter is varied at a time; the others stay nominal. Per point:
- a false alarm is any mode change in this healthy run;
- SYS-001 is judged from 5 s after each ±5° step until the next step.

The first failing point is reported at the resolution of the grid.

## 3. Results

| Parameter | Allocation or model | Last passing point | First failing point | What fails first | Margin |
|---|---|---|---|---|---|
| Actuator τ, slower | 0.008176–0.016352 s | 0.040 s | 0.045 s | False elevator fault (SYS-016), at the −5° step | **2.4×** the allocation's upper end |
| Actuator τ, faster | as above | 0.002 s (lowest tested) | none | — | no limit found |
| Actuator slew rate | ≥ 6.16 rad/s (CR-006) | 3.25 rad/s | 3.0 rad/s | False elevator fault (SYS-016), during the 30° ramp | **1.9×** below the allocation |
| Sensor latency | 0 (ASM-12) | 60 ms | 70 ms | SYS-001: oscillation no longer settles to 0.5° in 5 s | 6 frames |

Where SYS-001 fails together with a false alarm (τ ≥ 0.045 s, slew ≤ 2.5 rad/s), the
cause is the false Fallback: the aircraft stops tracking. The control loop itself had
not degraded. Overshoot of the first step grows slowly with τ (0.69° → 0.76° up to
0.04 s) and fast with latency (0.71° at 0 ms, 0.90° at 30 ms, 2.47° at 60 ms, 3.40° at
70 ms).

## 4. Findings

1. **The false-alarm limit for a slow actuator matches the hand estimate.** The FSW model
   assumes τ_m = 0.012264 s. During a command ramp at the rate limit (3.554 rad/s), a
   slower actuator lags the model by 3.554 × (τ − τ_m). That passes 0.10 rad at τ ≈ 0.040 s,
   and the sweep finds the limit between 0.040 and 0.045 s.
2. **A faster actuator never causes a false alarm.** Its lag difference is at most
   3.554 × τ_m = 0.044 rad, below the threshold.
3. **The CR-006 slew allocation has a 1.9× margin.** False alarms start between 3.25 and
   3.0 rad/s: below the command ramp rate (3.554 rad/s) the actuator falls steadily
   behind during long ramps. The no-load servo rating (6.16 rad/s, a limitation in
   CR-006) may lose up to about half its speed under aerodynamic load before this bites.
4. **Latency is the narrowest margin.** 60 ms passes and 70 ms fails SYS-001; the
   overshoot has already tripled by 50 ms. A real sensor's transport delay should be
   measured and allocated before this result is relied on, and it does not cause false
   elevator faults at any delay tested.

## 5. Limits of the study

- One parameter at a time; combined effects (a slow actuator **and** latency) are not
  explored.
- Same design point and simulator as everything else (CONOPS §6a).
- The grid resolution bounds each limit: τ to 5 ms, slew rate to 0.25 rad/s, latency to
  10 ms.
