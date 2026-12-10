# Functional Hazard Assessment (FHA): Pitch Control Function

| Item | Value |
|---|---|
| Document | FHA |
| Phase | 1 |
| Status | Rev. 2 — §4a sensitivity to ASM-13 (ER1-02). Rev. 1 — Safe mode renamed Fallback; HAZ-08 rationale no longer claims the aircraft stays near trim (CR-004). Rev. 0 approved by Ishmael, 2026-12-10; revs 1–2 self-reviewed by Claude, Ishmael review pending |
| Scope | Pitch Control Function (PCF) as bounded in [CONOPS](../conops.md) §2 |
| Flight phase | Steady, wings-level cruise only (CONOPS §1.1) |

An FHA asks, for each function: **what happens to the aircraft, the remote crew and
people on the ground if this function is lost, or does the wrong thing?** It then ranks
each answer by severity. That severity sets how much development rigour the function
needs (its DAL).

This FHA is **qualitative** (Phase 1 decision D3). It assigns qualitative probability
objectives but no numbers. Showing that the design meets them would need a fault-tree
analysis with reliability data, which is outside this project's scope (§6).

---

## 1. Severity classification scheme

The five classes are the ones used for manned aircraft (ARP4761A; FAA AC 25.1309-1B,
2024). For an aircraft with nobody on board, the effects are read in terms of the
**remote crew** and **third parties**, following the definitions in EASA
SC-RPAS.1309-01 Issue 2, Appendix 1, §7.1 (ref. [2]). Those definitions are
paraphrased below.

| Class | Meaning for this RPAS (paraphrase of ref. [2] §7.1) | Qualitative objective (ref. [2] Table 1) |
|---|---|---|
| No Safety Effect | No effect on safety, operational capability or remote-crew workload | None |
| Minor | Slight reduction in safety margins or capability; slight increase in workload, well within the crew's capability | Probable |
| Major | Significant reduction in safety margins or capability, or significant increase in workload / impaired crew efficiency | Remote |
| Hazardous | Loss of the aircraft where no fatality is reasonably expected; **or** large reduction in safety margins; **or** workload so high the crew cannot be relied on to do their tasks | Extremely Remote |
| Catastrophic | Expected to result in one or more fatalities | Extremely Improbable, and not from a single failure |

**What decides Hazardous versus Catastrophic here.** An uncontrolled descent of an 11 kg
aircraft can kill someone on the ground. The difference between Hazardous and
Catastrophic is therefore **where the aircraft flies**, not how it fails. CONOPS ASM-13
limits operations to sparsely populated areas with no flight over assemblies of people.
On that basis, loss of the aircraft is classified **Hazardous** (ref. [2] §7.1, Hazardous
item i).
- This makes ASM-13 a **safety-relevant assumption**: if it is removed, every Hazardous
  classification below that involves loss of the aircraft must be reassessed as
  Catastrophic.

---

## 2. Functions

| ID | Function | Allocated to |
|---|---|---|
| FN-01 | Control pitch attitude to the reference in cruise | PCF: validation, monitor, mode manager, controller |
| FN-02 | Provide pitch attitude and pitch-control status to the remote crew | PCF: display output (to the GCS primary flight display) |

---

## 3. Failure conditions

Each function is considered for **loss** (it stops) and **malfunction** (it does the
wrong thing), and for whether the crew is **made aware** (annunciated) or not.
"Unannunciated" failures are usually worse, because nobody knows to act.

| ID | Fn | Failure condition | Effect on aircraft | Effect on remote crew | Effect on third parties | Class | Rationale | Related faults |
|---|---|---|---|---|---|---|---|---|
| HAZ-01 | FN-01 | Loss of pitch-attitude control | Pitch no longer held; departure from controlled flight is likely | Must intervene, with high workload; recovery may be impossible | Ground impact in a sparsely populated area (ASM-13) | **Hazardous** | Likely loss of the aircraft, no fatality reasonably expected (ref. [2] §7.1 Hazardous i) | F5 |
| HAZ-02 | FN-01 | Erroneous pitch control from invalid pitch-rate data, unannunciated | The rate-damping term acts on false data: oscillation or divergence in pitch | Unaware until the aircraft's motion is visibly abnormal | Possible ground impact (ASM-13) | **Hazardous** | Can lead to loss of the aircraft. The crew gets no cue, so they cannot be relied on to intervene in time | F1, F2, F3 |
| HAZ-03 | FN-01 | Erroneous pitch control from invalid pitch-attitude data, unannunciated | The aircraft is driven to a wrong attitude: sustained climb (towards stall) or dive | Unaware; the display may also be misleading (HAZ-06) | Possible ground impact (ASM-13) | **Hazardous** | Can lead to loss of the aircraft, and the crew's main cue is itself corrupted | F4, F7 |
| HAZ-04 | FN-01 | Elevator does not follow its command (jam or runaway), unannunciated | Pitch control lost or fixed at a wrong deflection | Unaware that the control law has no authority | Possible ground impact (ASM-13) | **Hazardous** | Can lead to loss of the aircraft. Annunciation at least lets the crew start emergency procedures | F5 |
| HAZ-05 | FN-01 | Elevator command beyond safe limits | Large pitch excursion; possible stall | Large, unexpected attitude change | Possible ground impact (ASM-13) | **Hazardous** | A large excursion near the ground or into a stall can lead to loss of the aircraft | F6 |
| HAZ-06 | FN-02 | Misleading pitch attitude displayed (invalid value shown as valid) | None directly while the PCF is controlling | Crew may act on false attitude, especially when taking over after a Fallback annunciation | Possible ground impact (ASM-13) if the crew acts on it | **Hazardous** | Misleading primary attitude information at the moment the crew relies on it can lead to loss of the aircraft (ref. [2] §7.1 Hazardous iii). Worse than HAZ-07, because the crew does not know the data is wrong | F4, F7 |
| HAZ-07 | FN-02 | Loss of pitch-attitude display, annunciated (value removed, failure flag shown) | None directly | Crew knows attitude is unavailable; significant workload increase if they need to intervene | None expected | **Major** | Crew is aware and can treat the data as lost; significant workload increase (ref. [2] §7.1 Major) | F4 |
| HAZ-08 | FN-02 | Missing or wrong mode / fault annunciation | None directly. The aircraft may be in Degraded or Fallback mode without the crew knowing | Delayed corrective action | None expected directly | **Major** | In Fallback mode the elevator is held at trim. This is not a safe state: away from the design point the aircraft departs from trimmed flight, slowly near it (TP-005: about 0.1 °/s pitch-up after entry from a 5° climb, calm air). Delay reduces safety margins significantly; Major is kept on the basis that this departure is slow, which is only shown near the design point and within the short-period model (Q-1, CR-004: Major confirmed by Ishmael, 2026-12-10) | All mode transitions |

**Loss versus malfunction for the display (HAZ-06 and HAZ-07).** Losing the pitch
display (crew aware) is classified one level lower than a misleading display (crew
unaware). That is why the system must **remove** invalid data and flag it rather than
keep showing the last value. The same principle drives display design on crewed
aircraft.

---

## 4. Development assurance level (DAL)

| Function | Worst failure condition | Class | FDAL |
|---|---|---|---|
| FN-01 | HAZ-01 … HAZ-05 | Hazardous | **B** |
| FN-02 | HAZ-06 | Hazardous | **B** |

**Rationale:**
1. **FDAL from severity.** ARP4754B assigns a function DAL from its most severe failure
   condition: Catastrophic → A, Hazardous → B, Major → C, Minor → D,
   No Safety Effect → E. Both functions have a Hazardous condition, so both are FDAL B.
2. **No reduction for architecture.** ARP4754B allows a lower DAL when independent
   items together contribute to a failure condition. Here each function is implemented
   by **one** software item with single sensors (ASM-10), so there is no independence to
   claim and no reduction is taken.
3. **One software level.** All of `src/fsw` is one executable with no partitioning. A
   component of lower criticality (for example display output) cannot be shown to be
   protected from the others. The whole software item therefore takes the highest
   level: **IDAL B → DO-178C-style Level B** objectives.
4. **Note on ref. [2] Table 2.** EASA's special condition, written for type-certified
   RPAS in the CS-VLA/CS-VLR classes, would allow **DAL C** for a Hazardous condition.
   This project keeps **B**: it is the ARP4754B default mapping, it is the more
   conservative choice, and the aircraft here is not in that certification class
   anyway (ref. [2] applies to type-certified RPAS only).

**What Level B means in practice for this project:**
- Requirements-based tests (normal range and robustness).
- Statement and decision structural coverage.
- Traceability.
- Reviews.

MC/DC coverage is a Level A objective. The single MC/DC example in Phase 7 goes beyond
Level B, as a demonstration.

Level B also expects some activities to be done **independently**. This project has
one person, so independence cannot be achieved. That is recorded as a known gap, in
line with the README disclaimer.

---

## 4a. Sensitivity to ASM-13 (added in rev. 2, external review 01, ER1-02)

The classification above **depends on ASM-13**: operations limited to sparsely populated
areas, with no flight over assemblies of people. The external review asked for the
classifications relying on it to be reassessed. They are kept, because ASM-13 is part of
the operating concept, but this section records what removing it would change, so the
dependency is visible and costed.

**1. Classifications.** HAZ-01 … HAZ-06 each have "ground impact (ASM-13)" as their
effect on third parties. Without ASM-13 an impact can be expected to kill someone, so all
six become **Catastrophic** (ref. [2] §7.1). HAZ-07 and HAZ-08 list no direct effect on
third parties and stay **Major**.

| Hazard | With ASM-13 | Without ASM-13 |
|---|---|---|
| HAZ-01 … HAZ-06 | Hazardous | **Catastrophic** |
| HAZ-07, HAZ-08 | Major | Major |

**2. Assurance levels.** By the ARP4754B mapping in §4, FN-01 and FN-02 become
**FDAL A**. The single, unpartitioned software item becomes **IDAL A**, so DO-178C-style
**Level A** objectives apply. The main addition for this project: **MC/DC becomes a
required objective**, not the demonstration it is today. CI's compiler (GCC 13) cannot
measure it, so the CI toolchain would have to change (the local MC/DC run uses GCC 15).
Level A also requires more objectives to be met with independence, which a one-person
project cannot provide.

**3. The architecture, not just the rigour, would have to change.** The qualitative
objective for Catastrophic is **Extremely Improbable, and not from a single failure**
(ref. [2] Table 1, §1 above). Today several single failures lead to a Catastrophic
condition with no detection or no recovery:

| Single failure | Effect | Why the current design cannot prevent it |
|---|---|---|
| Attitude-sensor drift or bias (R-01) | HAZ-03, HAZ-06 | One attitude sensor, nothing to compare with (ASM-10) |
| Gyro polarity reversed (R-02) | HAZ-02: sustained ±15° pitch oscillation (TP-016) | Every sample is valid; no rate cross-check |
| Gyro stuck with a live counter (R-03) | HAZ-02 | Freshness is judged by the counter |
| Elevator jam away from trim or runaway (R-04) | HAZ-04, HAZ-01: −68° pitch within 1 s (TP-012) | Detected, but Fallback cannot move the elevator |

Meeting "not from a single failure" would need redundancy: a second, dissimilar attitude
source with a cross-comparison monitor, and an attitude/rate consistency check (ER1-11
study: [consistency_study.md](../reviews/consistency_study.md)) for R-01 to R-03; and
actuator-level protection, such as a power cut-off, a clutch or a redundant surface, for
R-04. A redundant architecture could then argue independence and recover part of the DAL
reduction that §4 rationale 2 cannot take today.

**4. Quantitative analysis becomes unavoidable.** "Extremely Improbable" has to be shown
with a fault-tree analysis and failure rates (§6). That is outside this project.

**Conclusion.** ASM-13 is the single assumption holding this FHA at Hazardous / DAL B.
Removing it is not a paperwork change: it moves six hazards to Catastrophic, the software
to Level A, and it requires a redundant architecture. Any change to the area of
operations must therefore reopen this FHA, the FMEA and the system requirements.

---

## 5. Hazard-to-requirement mapping

Every failure condition must be covered by at least one system requirement
(`requirements/system.yaml`, field `hazards:`). That is the Phase 1 exit criterion. The
mapping is checked by script at the end of Phase 1 and recorded in
[phase_log.md](../phase_log.md). From Phase 8 on, the trace matrix generator checks it.

---

## 6. Limitations of this FHA

- **Qualitative only.** Whether a single-sensor, single-channel design meets
  "Extremely Remote" for its Hazardous conditions needs a fault-tree analysis with
  component failure rates. None are available, and inventing them is not allowed
  (project rule 3). This is the main open safety question, and it is **not** answered
  here.
- **Cruise only.** Other flight phases would add failure conditions, such as pitch
  control loss during landing.
- **Boundary.** Command-and-control link loss, GCS failures and the crew's emergency
  procedures are outside the PCF boundary. They are noted in the [FMEA](FMEA.md) where
  they interact with the PCF.

---

## 7. References

1. [CONOPS](../conops.md), rev. 1 (assumptions ASM-01 … ASM-13).
2. EASA, *Special Condition SC-RPAS.1309-01: Equipment, systems, and installations*,
   Issue 2, 12 Oct 2015, Appendix 1 (AMC), §7.1, Table 1 and Table 2.
   <https://www.easa.europa.eu/sites/default/files/dfu/SC-RPAS.1309-01_Iss02.pdf>
3. SAE ARP4754B, *Guidelines for Development of Civil Aircraft and Systems*:
   FDAL/IDAL assignment.
4. SAE ARP4761A, *Guidelines for Conducting the Safety Assessment Process on Civil
   Aircraft, Systems, and Equipment*: FHA method.
5. FAA AC 25.1309-1B, *System Design and Analysis*, 2024: origin of the manned-aircraft
   five-class scale. Not quoted; the text was not available to this project.

---

## 8. Review record

| Date | Reviewer | Result | Notes |
|---|---|---|---|
| 2026-12-10 | Ishmael | Approved | Phase 1 |
| 2026-12-10 | Claude (self-review) | Ishmael review pending | Rev. 1: Fallback rename; HAZ-08 rationale (CR-004, ER1-01/05). Q-1 (is Major still right for HAZ-08?) decided by Ishmael: keep Major |
| 2026-12-10 | Claude (self-review) | Ishmael review pending | Rev. 2: §4a sensitivity to ASM-13; classifications unchanged (ER1-02) |
