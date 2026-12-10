# Concept of Operations: Pitch Control Function (PCF)

| Item | Value |
|---|---|
| Document | CONOPS |
| Phase | 0 |
| Status | Rev. 7 — declared envelope §6a (ER1-06). Rev. 6 — actuator slew-rate allocation (CR-006). Rev. 5 — freshness interface contract (CR-005). Rev. 4 — Safe mode renamed Fallback, fallback envelope stated (CR-004). Rev. 3 — resolved TBD values written into ASM-11, ASM-12 and §6.5–6.6; rev. 2 freshness mechanism (CR-001). Revs 2–7 self-reviewed by Claude, Ishmael review pending |

This document fixes **what the system is, where it stops, what we assume about the
world around it, and the flight condition every later analysis is linearised about**.
Later phases trace back to it. Requirements (Phase 2) cite assumption IDs (`ASM-nn`);
the plant model (Phase 3) is checked against the numbers in Section 6.

Rule for numbers: every value below either cites a source or is marked
`TBD-<name>` with a note on how it will be justified.

---

## 1. Operational scenario

### 1.1 Mission context

A small, electrically powered fixed-wing UAV flies a low-altitude survey leg. It is
supervised by a remote pilot at a ground control station (GCS). The GCS shows a primary
flight display (PFD) with pitch attitude, the active pitch-control mode and failure
annunciations.

This project covers **one flight phase only: steady, wings-level cruise**. Take-off,
climb, descent, turns and landing are out of scope.

### 1.2 Normal operation

1. An outer loop (or the remote pilot) sets a **pitch-attitude reference**.
2. The Pitch Control Function (PCF) reads pitch attitude from the attitude sensor and
   pitch rate from the rate gyro. It checks that both are valid and commands the
   elevator so that the aircraft holds the reference. The control law is PI
   pitch-attitude hold with pitch-rate damping (mode **Normal**).
3. The PCF sends the active mode and the pitch attitude to the PFD.

### 1.3 Degraded and failure operation

The PCF monitors its inputs and the elevator. When it detects a fault it moves to a
more conservative mode. **Transitions only move toward Fallback, and they latch.** There is
no automatic recovery.

| Situation (examples) | Mode | What the aircraft does | What the remote pilot sees |
|---|---|---|---|
| All inputs valid | Normal | PI attitude hold with rate damping | Mode NORMAL, pitch attitude shown |
| Pitch rate lost, stale or out of range | Degraded | Attitude-only proportional control, reduced gain, narrower elevator command limit | Mode DEGRADED annunciated |
| Pitch attitude invalid, or elevator does not follow its command | Fallback | Elevator commanded to trim (Section 5). Not a safe state: trim is only right at the design point, and the aircraft departs from it elsewhere | Mode FALLBACK, fault annunciated; if attitude is invalid the pitch value is removed and a failure flag is shown |

What the remote pilot does after a Fallback annunciation (manual takeover, return home) is
an operational procedure **outside this system's boundary**. Fallback mode is a
hand-over to the pilot, not a protected state: its command (δe_trim) is defined only for
the design point (Section 5: ASM-02, ASM-03, ASM-05, ASM-09). From any other condition
the aircraft departs from trimmed flight, and how it behaves after that is not
established by this project (CR-004).

The display behaviour is part of the safety argument, not a cosmetic feature. **The PFD
must never show a pitch value the PCF knows is invalid.** Misleading data on a display
is generally worse than missing data.

---

## 2. System boundary

### 2.1 Context diagram

```
             pitch-attitude reference
   Outer loop / remote pilot ───────────────┐
                                            ▼
  ┌─────────────┐ θ, validity, freshness ┌─────────────────────────────────────┐  δe_cmd   ┌──────────────┐
  │ Attitude    │───────────────────────▶│      PITCH CONTROL FUNCTION (PCF)   │──────────▶│  Elevator    │
  │ sensor      │                        │  ── inside the boundary ──          │           │  actuator    │
  └─────────────┘                        │  validation → monitor → mode mgr    │◀──────────│              │
  ┌─────────────┐ q, validity, freshness │  → controller → display output      │  δe_pos   └──────┬───────┘
  │ Pitch-rate  │───────────────────────▶│                                     │                  │ deflection
  │ gyro        │                        └──────────────┬──────────────────────┘                  ▼
  └─────────────┘                                       │ mode, pitch value/removed,     ┌──────────────┐
        ▲                                               │ failure flag                   │  Airframe    │
        │                 aircraft motion               ▼                                │  (Aerosonde) │
        └───────────────────────────────────────  GCS primary flight display            └──────────────┘
```

**Inside the boundary** (built in `src/fsw/`, verified to the requirements):
input validation, fault monitoring, mode management, control law, display output.

**Outside the boundary** (modelled in `src/sim/` as test equipment, not verified as
flight software): airframe, attitude sensor, pitch-rate gyro, elevator actuator, the
reference source, the autothrottle, the lateral autopilot and the PFD itself.

### 2.2 Interfaces

| ID | Signal | Direction | Units | Source / sink |
|---|---|---|---|---|
| IF-01 | Pitch-attitude reference θ_ref | In | rad | Outer loop / remote pilot |
| IF-02 | Pitch attitude θ_meas + validity flag + freshness indication | In | rad, bool | Attitude sensor |
| IF-03 | Pitch rate q_meas + validity flag + freshness indication | In | rad/s, bool | Pitch-rate gyro |
| IF-04 | Elevator position δe_pos | In | rad | Elevator actuator feedback |
| IF-05 | Elevator command δe_cmd | Out | rad | Elevator actuator |
| IF-06 | Active mode (NORMAL / DEGRADED / FALLBACK) | Out | enum | PFD |
| IF-07 | Displayed pitch attitude, or "removed" | Out | rad / flag | PFD |
| IF-08 | Pitch failure flag and fault annunciation | Out | bool / enum | PFD |

The freshness indication (IF-02, IF-03) is a **32-bit sample sequence counter**
(Phase 2 decision D2, CR-001, [TBD register](tbd_register.md)). **Interface contract
(CR-005):**
- The sensor delivers one sample per frame and increments the counter by exactly 1 per
  sample, wrapping from 0xFFFFFFFF to 0.
- A sample is fresh only if its counter is the previous frame's counter + 1 (modulo
  2³²). A repeated, skipped, backward or reset counter is rejected for that frame; the
  next consecutive counter is fresh again.
- **Sample age** is not checked. It is not applicable while sampling is synchronous
  with the frame and transport latency is negligible (ASM-12). If that assumption is
  removed, the interface needs a timestamp and the PCF an age check.
- **Start-up:** the first sample after initialisation has no predecessor and is fresh.
  Until a sample is accepted the controller uses the trim defaults (HLR-003).

---

## 3. Sign conventions

These follow the source of the aircraft data (Beard & McLain, ref. [1]):

- Body axes: x forward, y right wing, z down.
- θ (pitch attitude), q (pitch rate) and α (angle of attack) are **positive nose-up**.
- δe (elevator deflection) is **positive trailing-edge down**, which gives a
  **nose-down** moment. That is why C_mδe < 0.
- Angles are in radians in all equations. Degrees appear only in parentheses for
  readability.

---

## 4. Assumptions

Each assumption carries an ID so requirements and analyses can cite it. If one is
violated, the model in Sections 5–6 no longer holds for that case.

| ID | Assumption | Why it is reasonable / how it is controlled |
|---|---|---|
| ASM-01 | The airframe is the Aerosonde small UAV, with the parameter set in ref. [2]. | A published, complete data set for a real small fixed-wing UAV. Avoids inventing aerodynamic data. |
| ASM-02 | Flight condition is steady, wings-level, unaccelerated level flight (γ = 0) at V = 25 m/s. | 25 m/s is the nominal airspeed used for this airframe in ref. [2] (`u0 = 25`). |
| ASM-03 | Atmosphere is ISA sea level: ρ = 1.225 kg/m³, g = 9.80665 m/s². | Standard, citable values (ref. [3]). The survey leg is at low altitude. Below a few hundred metres ISA density changes by about 1 % per 100 m, which barely moves the short-period mode. Ref. [2] uses ρ = 1.2682 kg/m³ (+3.5 %); this project uses ISA instead so the value has a traceable standard behind it. |
| ASM-04 | Airspeed is held constant by an autothrottle outside the boundary. | Lets us use the short-period approximation (Section 6): only α, q and θ change; speed stays at 25 m/s. |
| ASM-05 | Lateral-directional motion is decoupled and held wings-level by a separate function. | Standard decoupling for symmetric flight near wings-level. |
| ASM-06 | The aircraft is a rigid body, and the aerodynamics are linear in α, q and δe near trim. | Ref. [2] blends linear lift with a flat-plate stall model using a weight σ(α). At α_trim, σ = 9.0 × 10⁻¹⁰ (computed with M = 50, α₀ = 0.47 rad from ref. [2]), so the linear term is exact to well below one part in a million. |
| ASM-07 | The C_mα̇ (α-rate) pitching-moment term is neglected. | Ref. [2] provides no C_mα̇. Neglecting it under-predicts short-period damping by an unquantified amount. Recorded as a model limitation. |
| ASM-08 | Thrust acts through the centre of gravity and along the flight path. Its component normal to the flight path is neglected. | Thrust produces no pitching moment (consistent with ref. [2]). At α ≈ 3° the normal component is T·sin α ≈ 0.05 T, small compared with lift. |
| ASM-09 | Calm air: no gusts or turbulence in the baseline. | Disturbances, if used, are explicit scenario inputs in Phase 6, never hidden in the model. |
| ASM-10 | Each sensed quantity has a single sensor (no redundancy). | Monitoring therefore relies on validity flags, range checks, freshness and elevator command/position comparison. A slow bias on a single sensor cannot be detected this way (fault F7, residual risk). |
| ASM-11 | The PCF runs at a fixed frame rate of 100 Hz (T = 0.01 s). | Must be fast compared with the short-period mode (ω_n ≈ 10.8 rad/s, Section 6.4). A 5° sampling phase-lag budget needs ≥ 61.8 Hz; 100 Hz costs 3.09° ([TBD register](tbd_register.md) §2.1, decision D1, was `TBD-frame-rate`). |
| ASM-12 | Elevator travel limit ±45°. Actuator: first-order lag with 0.008176 s ≤ τ ≤ 0.016352 s, slew rate ≥ 6.16 rad/s (CR-006). Gyro noise σ = 0.13 °/s; attitude sensor noise-free. Sensor latency 0 (synchronous sampling). | Limit: source autopilot for this airframe (`controllers/autopilot.py`, same repository and commit as ref. [2]); contains δe_trim = −7.69° (Section 5). τ: design allocation to the actuator (≤ 10° lag at ω_n; lower bound from CR-003). Slew rate: allocation from the reference servo's slowest rated speed, a no-load figure (TBD register §2.4). Gyro noise: `parameters/sensor_parameters.py`, same repository and commit. No sourced attitude-sensor noise, so none is modelled (limitation). Latency: assumption. Derivations and sources in the [TBD register](tbd_register.md) (was `TBD-elevator-limit`, `TBD-actuator-bandwidth`, `TBD-sensor-noise`, `TBD-sensor-latency`). |
| ASM-13 | Operations are limited to sparsely populated areas, with no flight over assemblies of people. This is an operational limitation enforced outside the system boundary (operator procedures and flight planning). | With this limitation, loss of the aircraft can reasonably be expected not to cause a fatality, so the FHA classifies it as Hazardous rather than Catastrophic (definitions from ref. [4] §7.1). If this limitation is removed, the FHA classification and the DAL must be reassessed. |

---

## 5. Trim condition

**Trim** is the steady flight condition where all forces and moments balance, so nothing
changes with time. Every linear model below describes small deviations *from* this point.

### 5.1 Data

| Symbol | Meaning | Value | Source |
|---|---|---|---|
| m | Mass | 11.0 kg | [2] |
| J_y | Pitch moment of inertia | 1.135 kg·m² | [2] |
| S | Wing area | 0.55 m² | [2] |
| c | Mean aerodynamic chord | 0.18994 m | [2] |
| C_L0 | Lift coefficient at α = 0, δe = 0 | 0.23 | [2] |
| C_Lα | Lift-curve slope | 5.61 /rad | [2] |
| C_Lq | Lift due to pitch rate | 7.95 /rad | [2] |
| C_Lδe | Lift due to elevator | 0.13 /rad | [2] |
| C_m0 | Pitching moment at α = 0, δe = 0 | 0.0135 | [2] |
| C_mα | Pitch stiffness | −2.74 /rad | [2] |
| C_mq | Pitch damping | −38.21 /rad | [2] |
| C_mδe | Elevator control power | −0.99 /rad | [2] |
| V | Trim airspeed | 25 m/s | ASM-02 |
| ρ | Air density | 1.225 kg/m³ | ASM-03 |
| g | Gravity | 9.80665 m/s² | ASM-03 |

C_mα < 0 means the aircraft is **statically stable in pitch**: if the nose goes up,
the moment pushes it back down.

### 5.2 Equilibrium equations

Dynamic pressure:

$$\bar q = \tfrac{1}{2}\rho V^2 = \tfrac12 (1.225)(25)^2 = 382.81\ \text{Pa}$$

In level flight lift balances weight (γ = 0, ASM-08), and at trim q = 0:

$$\text{Lift: } \bar q S\,(C_{L0} + C_{L\alpha}\alpha + C_{L\delta_e}\delta_e) = m g$$

The pitching moment is zero (q = 0, ASM-08):

$$\text{Moment: } C_{m0} + C_{m\alpha}\alpha + C_{m\delta_e}\delta_e = 0$$

The lift coefficient needed to carry the weight:

$$C_{L,\text{req}} = \frac{m g}{\bar q S} = \frac{(11.0)(9.80665)}{(382.81)(0.55)} = \frac{107.873}{210.547} = 0.51235$$

This gives two linear equations in two unknowns (α, δe):

$$
\begin{bmatrix} C_{L\alpha} & C_{L\delta_e} \\ C_{m\alpha} & C_{m\delta_e} \end{bmatrix}
\begin{bmatrix} \alpha \\ \delta_e \end{bmatrix}
=
\begin{bmatrix} C_{L,\text{req}} - C_{L0} \\ -C_{m0} \end{bmatrix}
=
\begin{bmatrix} 0.28235 \\ -0.0135 \end{bmatrix}
$$

Solve with Cramer's rule. The determinant is

$$D = C_{L\alpha}C_{m\delta_e} - C_{L\delta_e}C_{m\alpha} = (5.61)(-0.99) - (0.13)(-2.74) = -5.1977$$

$$\alpha_{\text{trim}} = \frac{(0.28235)(-0.99) - (0.13)(-0.0135)}{-5.1977} = \frac{-0.27778}{-5.1977} = 0.053441\ \text{rad}\ (3.062^\circ)$$

$$\delta_{e,\text{trim}} = \frac{(5.61)(-0.0135) - (-2.74)(0.28235)}{-5.1977} = \frac{0.69790}{-5.1977} = -0.13427\ \text{rad}\ (-7.693^\circ)$$

Since γ = 0, θ_trim = α_trim = 0.053441 rad (3.062°), and q_trim = 0.

### 5.3 Trim result

| Quantity | Value | Comment |
|---|---|---|
| V | 25 m/s | ASM-02 |
| α_trim = θ_trim | 0.05344 rad (3.062°) | Far below the stall-blend angle α₀ = 0.47 rad (26.9°) in ref. [2] |
| δe_trim | −0.1343 rad (−7.693°) | Trailing-edge up. This is the **Fallback-mode elevator command** (Section 1.3) |
| q_trim | 0 | Steady |

**Sanity checks:**
- A small positive α carries the weight at this speed, which is plausible for a
  cruise wing.
- Trailing-edge-up elevator is needed to cancel the nose-down moment from C_mα·α. That
  moment is larger than the nose-up C_m0, so the sign makes sense.

---

## 6. Linear short-period model

### 6.1 Why a short-period model

A fixed-wing aircraft's longitudinal motion has two natural modes:
- **Short period:** fast and well damped. α and q change while speed stays almost
  constant. It typically lasts about a second.
- **Phugoid:** slow and lightly damped. Speed and altitude trade back and forth over
  tens of seconds.

A pitch-attitude controller acts on the **fast** one. ASM-04 holds speed constant, so
the phugoid is removed and the model needs only three states:

$$x = [\,\Delta\alpha,\ \Delta q,\ \Delta\theta\,]^T, \qquad u = \Delta\delta_e$$

Δ means "deviation from trim". The rest of this section drops the Δ.

### 6.2 Equations of motion

**Flight-path (normal force) equation.** In wind axes at constant speed, the rate of
change of flight-path angle γ is set by the force normal to the path:

$$m V \dot\gamma = L - m g\cos\gamma$$

With γ = θ − α, this means α̇ = q − γ̇. Linearise about γ₀ = 0. The gravity term
drops out to first order because d(cos γ)/dγ = −sin γ = 0 at γ = 0. The lift
perturbation is

$$\Delta L = \bar q S\left(C_{L\alpha}\,\alpha + C_{Lq}\frac{c}{2V}q + C_{L\delta_e}\delta_e\right)$$

so

$$\dot\alpha = -\frac{\bar q S C_{L\alpha}}{mV}\,\alpha + \left(1 - \frac{\bar q S C_{Lq}\,c}{2 m V^2}\right) q - \frac{\bar q S C_{L\delta_e}}{mV}\,\delta_e$$

Drag does not appear because it acts along the path. That is the speed equation, which
is removed by ASM-04. (Textbooks that work in body/stability axes get a small
"+C_D" term inside the α coefficient. Here C_D at trim ≈ C_Dp + (C_L0 + C_Lα·α)²/(π e AR) = 0.043 + 0.0065 ≈ 0.050 (drag model and values from ref. [2]), under 1 % of C_Lα = 5.61, so this is a
notational difference, not a modelling one.)

**Pitching-moment equation.**

$$J_y\,\dot q = \bar q S c\left(C_{m\alpha}\,\alpha + C_{mq}\frac{c}{2V}q + C_{m\delta_e}\delta_e\right)$$

(no C_mα̇ term, ASM-07; no thrust moment, ASM-08)

**Kinematics.** In wings-level flight θ̇ = q.

### 6.3 State-space form and numbers

$$
\dot x =
\begin{bmatrix} Z_\alpha & Z_q & 0 \\ M_\alpha & M_q & 0 \\ 0 & 1 & 0 \end{bmatrix} x
+
\begin{bmatrix} Z_{\delta_e} \\ M_{\delta_e} \\ 0 \end{bmatrix} u
$$

Intermediate values: q̄S = 210.547 N, q̄Sc = 39.9913 N·m, q̄Sc/J_y = 35.2346 s⁻².

| Term | Formula | Value | Units |
|---|---|---|---|
| Z_α | −q̄S·C_Lα / (mV) | −4.2952 | 1/s |
| Z_q | 1 − q̄S·C_Lq·c / (2mV²) | 0.97688 | — |
| Z_δe | −q̄S·C_Lδe / (mV) | −0.099531 | 1/s |
| M_α | (q̄Sc/J_y)·C_mα | −96.543 | 1/s² |
| M_q | (q̄Sc/J_y)·C_mq·c/(2V) | −5.1144 | 1/s |
| M_δe | (q̄Sc/J_y)·C_mδe | −34.882 | 1/s² |

### 6.4 Hand calculation of the short-period mode

The θ state is a pure integrator of q (eigenvalue 0). It does not affect α and q. The
short-period mode comes from the upper-left 2×2 block, whose characteristic equation is

$$s^2 - (Z_\alpha + M_q)\,s + (Z_\alpha M_q - Z_q M_\alpha) = 0$$

| Quantity | Calculation | Value |
|---|---|---|
| −(trace) | −(−4.2952 − 5.1144) | 9.4095 s⁻¹ |
| det | (−4.2952)(−5.1144) − (0.97688)(−96.543) = 21.967 + 94.311 | 116.28 s⁻² |
| Natural frequency ω_n | √det | **10.783 rad/s (1.716 Hz)** |
| Damping ratio ζ | 9.4095 / (2 ω_n) | **0.4363** |
| Eigenvalues | −ζω_n ± jω_n√(1−ζ²) | **−4.705 ± 9.703 j** |
| Damped period | 2π / 9.703 | 0.648 s |
| 2 % settling time (estimate) | 4 / (ζω_n) | 0.85 s |

**Steady-state response to an elevator step.** Set α̇ = q̇ = 0 in the 2×2 block. Then
x_ss = −A⁻¹B·δe, which gives

$$\frac{\alpha_{ss}}{\delta_e} = \frac{Z_q M_{\delta_e} - M_q Z_{\delta_e}}{\det} = -0.2974, \qquad
\frac{q_{ss}}{\delta_e} = \frac{M_\alpha Z_{\delta_e} - Z_\alpha M_{\delta_e}}{\det} = -1.2059\ \text{s}^{-1}$$

So a +1° elevator step (trailing-edge down) settles at Δα = −0.297° and
Δq = −1.21 °/s.
- θ keeps decreasing at that rate. That is expected: with speed held constant there is
  nothing to stop the aircraft pitching. This is not an instability. It is why the
  pitch-attitude loop has to be closed.

**Cross-check.** The values in this section were recomputed numerically (eigenvalues of
the 3×3 A matrix, linear solve for trim, Python/numpy). They agree to the precision
shown.

### 6.5 How Phase 3 uses this

Exit criterion for Phase 3: the simulated **open-loop** elevator step response must
match the hand calculation above:
- ω_n and ζ from the oscillation in α and q;
- the steady-state α and q per unit δe.

The match tolerance is 0.5 % relative. It was set in Phase 3 from the integration
method, step size and nonlinearity error estimates, not picked to make the test pass
([TBD register](tbd_register.md), was `TBD-sp-match-tolerance`). Measured errors are
in the [report](report.md) §7.3.

### 6.6 Model limitations (carried forward)

- No phugoid or speed changes (ASM-04): long-duration pitch behaviour is not represented.
- No C_mα̇ (ASM-07): C_mα̇ is normally negative, so leaving it out under-predicts
  damping by an amount we cannot quantify without data. This errs on the conservative
  side for stability margins.
- Linear about one trim point: valid only for small deviations. Large commands (fault
  F6) will be limited by elevator saturation (±45°, ASM-12). In Phase 3 the
  plant can use the nonlinear coefficient equations, keeping this linear model as the
  reference check.

---

## 6a. Declared envelope (added in rev. 7, external review 01, ER1-06)

Every verification result in this project holds **inside the envelope below, and only
there**. Each system requirement is claimed for this envelope. The external review asked
for validation beyond the nominal 25 m/s point; that was partially accepted: the
envelope is declared here instead of extended. Extending it would need a new trim
derivation and model check at every new operating point (Sections 5–6), which is outside
this project.

**Verified (with the evidence that covers it):**

| Dimension | Covered | Evidence |
|---|---|---|
| Flight condition | One design point: 25 m/s, ISA sea level, wings level, steady level flight (γ = 0), trim of Section 5 | MV_001..007 (model vs hand calculation); all closed-loop runs start here |
| Dynamics | Short period only; airspeed held constant (ASM-04) | Section 6; model limitations 6.6 |
| Air | Calm (ASM-09) | All scenarios |
| Pitch reference | Steps of ±5° (the specified maximum, SYS-001), and one 30° step (F6, 6× the maximum, to force saturation) | TP-001, TP-007 |
| Elevator actuator | Time constant across its allocation, 0.008176 to 0.016352 s; slew rate at the slowest allocated value, 6.16 rad/s | TP-011, all scenarios (CR-003, CR-006) |
| Sensors | Gyro noise σ = 0.13 °/s; attitude noise-free; latency 0, 10 and 20 ms | All scenarios; TP-017 |
| Faults | The 32 scenarios of TP-001..TP-017: single and combined sensor and actuator faults | Fault-mode matrix (check C9) |
| Duration | Up to 65 s per run | TP-008 |

**Not verified (outside the envelope):**
- Any other airspeed, altitude, density, mass or centre of gravity. The trim, the
  short-period roots, the gains and their margins all change with these.
- Turns, bank angle or sideslip (ASM-05). The consistency study (ER1-11) also relies on
  wings level.
- Gusts and turbulence.
- Speed changes and the phugoid: anything after the first few seconds of Fallback
  (report finding 9) is indicative only.
- Take-off, climb-out, approach and landing.
- Attitude-sensor noise, aerodynamic load on the servo, and actuator wear.
- Real hardware, timing and the ground-station link.

**Consequence for a reader.** "Verified" in the report, the trace matrix and the
procedures means verified **at this design point, in this simulator**. A different
operating point is not a parameter change: it reopens the trim (Section 5), the model
validation (Phase 3), the control design and its margins, and the closed-loop evidence.

---

## 7. Open TBDs from this document

> Superseded from rev. 2: the live status of every TBD is in
> [docs/tbd_register.md](tbd_register.md). All are resolved; rev. 3 writes the values
> into ASM-11, ASM-12 and §6.5–6.6. The table below is kept as the rev. 1 record.

| TBD | Needed by | How it will be justified |
|---|---|---|
| TBD-freshness-mechanism | Phase 2 (staleness HLR) | Choose sequence counter or frozen-value detection; record the rationale |
| TBD-frame-rate | Phase 2 | Documented rule relating sample rate to ω_n = 10.8 rad/s |
| TBD-elevator-limit | Phase 3 | Source for the Aerosonde, or a stated design choice with margin over δe_trim |
| TBD-actuator-bandwidth | Phase 3 | Source, or a stated design choice relative to ω_n |
| TBD-sensor-noise, TBD-sensor-latency | Phase 3 | Representative small-UAV sensor datasheet values, cited |
| TBD-sp-match-tolerance | Phase 3 | Integration error analysis |

---

## 8. References

1. R. W. Beard and T. W. McLain, *Small Unmanned Aircraft: Theory and Practice*,
   Princeton University Press, 2012. Equations of motion and sign conventions.
2. Aerosonde parameter file from the book's companion simulator:
   `mavsim_python/parameters/aerosonde_parameters.py`, repository
   `byu-magicc/mavsim_public`, commit `10363e0eaeb16a61a7463505f8e122a9eb7e2b4e`
   (2026-06-13).
   <https://github.com/byu-magicc/mavsim_public/blob/10363e0eaeb16a61a7463505f8e122a9eb7e2b4e/mavsim_python/parameters/aerosonde_parameters.py>
   Values used were copied from this file. They should be spot-checked against
   the Aerosonde parameter appendix of ref. [1] by the reviewer.
3. ISO 2533:1975, *Standard Atmosphere* (ISA sea-level ρ₀ = 1.225 kg/m³,
   g₀ = 9.80665 m/s²).
4. EASA, *Special Condition SC-RPAS.1309-01: Equipment, systems, and installations*,
   Issue 2, 12 Oct 2015, Appendix 1 (AMC), §7.1 failure-condition classification.
   <https://www.easa.europa.eu/sites/default/files/dfu/SC-RPAS.1309-01_Iss02.pdf>

---

## 9. Review record

| Date | Reviewer | Result | Notes |
|---|---|---|---|
| 2026-12-10 | Ishmael | Approved | Phase 0 exit criterion met |
| 2026-12-10 | Claude (self-review) | Ishmael review pending | Rev. 2: freshness = sequence counter (CR-001); §7 points to TBD register |
| 2026-12-10 | Claude (self-review) | Ishmael review pending | Rev. 3: resolved values from the TBD register written into ASM-11, ASM-12, §6.5 and §6.6. No value changed; text only |
| 2026-12-10 | Claude (self-review) | Ishmael review pending | Rev. 4: Safe mode renamed Fallback; §1.3 states that fallback is not a safe state and is defined only at the design point (CR-004) |
| 2026-12-10 | Claude (self-review) | Ishmael review pending | Rev. 5: freshness interface contract, sample age, start-up (CR-005) |
| 2026-12-10 | Claude (self-review) | Ishmael review pending | Rev. 6: ASM-12 actuator slew-rate allocation (CR-006) |
| 2026-12-10 | Claude (self-review) | Ishmael review pending | Rev. 7: §6a declared envelope (ER1-06) |
| 2026-12-10 | Ishmael | Approved | Rev. 1: ASM-13 (operational limitation supporting the FHA severity classification, Phase 1 decision D2) |
