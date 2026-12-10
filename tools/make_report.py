#!/usr/bin/env python3
"""Fill the generated sections of docs/report.md from the verification evidence, and plot
the closed-loop scenarios.

Usage: python3 tools/make_report.py   (after tools/reproduce.sh has produced the evidence)

Reads:   build/default/junit.xml (ctest: TC_, MV_, AN_ tests and their printed values)
         build/pytest.xml, build/closed_loop/metrics.json, build/closed_loop/*.csv
         build/coverage/summary.json, build/trace/trace_matrix.md
Writes:  the text between <!-- BEGIN GENERATED: name --> and <!-- END GENERATED: name -->
         markers in docs/report.md; figures to build/report/*.png
"""
import csv
import json
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
REPORT = ROOT / "docs" / "report.md"


def junit_cases(path):
    if not path.exists():
        return []
    out = []
    for tc in ET.parse(path).getroot().iter("testcase"):
        failed = tc.find("failure") is not None or tc.find("error") is not None or tc.get("status") == "fail"
        so = tc.find("system-out")
        out.append((tc.get("name"), not failed, so.text if so is not None and so.text else ""))
    return out


def section_verification():
    ctest = junit_cases(BUILD / "default" / "junit.xml")
    pyt = junit_cases(BUILD / "pytest.xml")
    def count(prefix):
        sel = [c for c in ctest if f".{prefix}_" in c[0]]
        return f"{sum(c[1] for c in sel)}/{len(sel)}"
    trace = (BUILD / "trace" / "trace_matrix.md").read_text().splitlines()[4] if (BUILD / "trace" / "trace_matrix.md").exists() else "not produced"
    rows = ["| Evidence | Passed / run |", "|---|---|",
            f"| Unit and integration tests, requirement-based (TC_) | {count('TC')} |",
            f"| Closed-loop test cases (pytest, TP-001..TP-015) | {sum(c[1] for c in pyt)}/{len(pyt)} |",
            f"| Model validation of the simulator (MV_) | {count('MV')} |",
            f"| Analyses justifying constants (AN_) | {count('AN')} |",
            "", f"Trace matrix: {trace}"]
    return "\n".join(rows)


def section_coverage():
    p = BUILD / "coverage" / "summary.json"
    if not p.exists():
        return "Coverage summary not produced."
    d = json.loads(p.read_text())
    return "\n".join(["| Metric (src/fsw, TC_ tests only) | Covered |", "|---|---|",
                      f"| Statements | {d['line_covered']}/{d['line_total']} ({d['line_percent']:.1f} %) |",
                      f"| Decisions | {d['decision_covered']}/{d['decision_total']} ({d['decision_percent']:.1f} %) |",
                      f"| Branches | {d['branch_covered']}/{d['branch_total']} ({d['branch_percent']:.1f} %) |",
                      f"| Functions | {d['function_covered']}/{d['function_total']} ({d['function_percent']:.1f} %) |"])


def section_model_and_analysis():
    lines = []
    for name, ok, out in junit_cases(BUILD / "default" / "junit.xml"):
        if ".MV_" in name or ".AN_" in name:
            for l in out.splitlines():
                if re.match(r"\[(MV|AN)_\d{3}\]", l):
                    lines.append(f"    {l.strip()}")
    return "Values printed by the tests in this run:\n\n" + ("\n".join(lines) if lines else "    (none found)")


def section_closed_loop():
    p = BUILD / "closed_loop" / "metrics.json"
    if not p.exists():
        return "Closed-loop metrics not produced."
    d = json.loads(p.read_text())
    rows = ["| Test | Measured |", "|---|---|"]
    for test, m in sorted(d.items()):
        if m:
            vals = ", ".join(f"{k} = {v:.4g}" if isinstance(v, float) else f"{k} = {v}" for k, v in sorted(m.items()))
            rows.append(f"| `{test}` | {vals} |")
    return "\n".join(rows)


def plot_scenarios():
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        return "matplotlib not installed: figures skipped."
    out = BUILD / "report"
    out.mkdir(parents=True, exist_ok=True)
    made = []
    for name, title in [("tp001_nominal_steps", "TP-001 nominal ±5° steps"),
                        ("tp002_f1_q_dropout", "TP-002 F1 gyro dropout at 5 s"),
                        ("tp005_f4_theta_invalid", "TP-005 F4 attitude invalid at 10 s"),
                        ("tp006_f5_elevator_stuck", "TP-006 F5 elevator stuck at 5 s"),
                        ("tp007_f6_saturation", "TP-007 F6 30° step (saturation)"),
                        ("tp008_f7_theta_drift", "TP-008 F7 slow attitude drift (not detected)")]:
        f = BUILD / "closed_loop" / f"{name}.csv"
        if not f.exists():
            continue
        rows = list(csv.DictReader(open(f)))
        t = [float(r["t"]) for r in rows]
        deg = 57.29577951308232
        fig, ax = plt.subplots(3, 1, figsize=(8, 7), sharex=True)
        ax[0].plot(t, [float(r["theta_ref"]) * deg for r in rows], "--", label="θ_ref")
        ax[0].plot(t, [float(r["theta"]) * deg for r in rows], label="θ (true)")
        ax[0].plot(t, [float(r["theta_meas"]) * deg if r["theta_valid"] == "1" else float("nan") for r in rows],
                   ":", label="θ (sensor, valid)")
        ax[0].set_ylabel("pitch [deg]"); ax[0].legend(fontsize=8); ax[0].set_title(title)
        ax[1].plot(t, [float(r["de_cmd"]) * deg for r in rows], label="δe command")
        ax[1].plot(t, [float(r["de_pos"]) * deg for r in rows], label="δe position")
        ax[1].set_ylabel("elevator [deg]"); ax[1].legend(fontsize=8)
        ax[2].step(t, [int(r["mode"]) for r in rows], where="post", label="mode (0 Normal, 1 Degraded, 2 Fallback)")
        ax[2].step(t, [0.5 * int(r["disp_pitch_fail"]) for r in rows], "--", where="post",
                   label="display pitch failure flag (0.5 = set)")
        ax[2].set_yticks([0, 0.5, 1, 2]); ax[2].set_yticklabels(["0", "0.5", "1", "2"])
        ax[2].set_xlabel("t [s]"); ax[2].legend(fontsize=8)
        fig.tight_layout(); fig.savefig(out / f"{name}.png", dpi=110); plt.close(fig)
        made.append(f"build/report/{name}.png")
    return "Figures (generated, not committed): " + ", ".join(f"`{m}`" for m in made)


def fill(text, name, body):
    pat = re.compile(rf"(<!-- BEGIN GENERATED: {name} -->\n).*?(\n<!-- END GENERATED: {name} -->)", re.S)
    if not pat.search(text):
        sys.exit(f"marker '{name}' not found in {REPORT}")
    return pat.sub(lambda m: m.group(1) + body + m.group(2), text)


def main():
    text = REPORT.read_text()
    for name, fn in [("verification", section_verification), ("coverage", section_coverage),
                     ("model_and_analysis", section_model_and_analysis),
                     ("closed_loop", section_closed_loop), ("figures", plot_scenarios)]:
        text = fill(text, name, fn())
    REPORT.write_text(text)
    print(f"report: generated sections written to {REPORT}")


if __name__ == "__main__":
    main()
