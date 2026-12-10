#!/usr/bin/env python3
"""Build the traceability matrix and fail if the assurance chain has a gap.

Usage:  python3 tools/trace_matrix.py   (after ctest and pytest have written JUnit XML)

Chain:  hazard (FHA) -> SYS -> HLR -> LLR -> code (// Implements:) -> tests (tags) -> results (JUnit)

Inputs
  requirements/{system,hlr,llr}.yaml
  docs/safety/FHA.md                         hazard IDs (table rows "| HAZ-nn |")
  src/fsw/*.cpp                              "// Implements: LLR-nnn[, ...]" above each function
  tests/unit/*.cpp                           "// Verifies: ..." above TEST(Suite, TC_nnn_<Normal|Robustness>_name)
  tests/closed_loop/test_*.py                docstring lines "Verifies: ...", "Procedure: TP-nnn" and
                                             "FailureModes: FM-nn[, ...]"
  docs/safety/FMEA.md                        failure modes ("| FM-nn |" rows) and the residual risks
                                             that name them ("| R-nn |" rows)
  build/default/junit.xml, build/pytest.xml  test results
  docs/reviews/*.md                          evidence for requirements verified by inspection/analysis

Outputs
  build/trace/trace_matrix.md, build/trace/trace_matrix.csv
  build/trace/fault_mode_matrix.md           failure mode -> tests (result) / residual risk (ER1-18)

Exit status 1 if any of these checks fails (each is listed in the report):
  C1 every hazard is covered by at least one SYS requirement
  C2 every parent link points to an existing requirement; every non-derived HLR/LLR has a parent
  C3 every SYS has an HLR child and every HLR has an LLR child
  C4 every LLR is implemented by at least one tagged function; every code tag names an existing LLR
  C5 every requirement-based test names existing requirements (no test without a requirement)
  C6 every requirement has passing verification evidence (a passing tagged test, or a review/analysis record)
  C7 every LLR has a passing Normal and a passing Robustness unit test
  C8 every tagged test has a result, and no requirement-based test failed
  C9 every FMEA failure mode has a passing tagged test, or is named by a residual risk, or its
     equipment is outside the system boundary; every FailureModes tag names an existing one
"""
import csv
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "build" / "trace"
ID_RE = re.compile(r"\b(?:SYS|HLR|LLR)-\d{3}\b")
FM_RE = re.compile(r"\bFM-\d{2}[a-z]?\b")


def load_requirements():
    reqs = {}
    for level in ("system", "hlr", "llr"):
        for r in yaml.safe_load((ROOT / "requirements" / f"{level}.yaml").read_text()):
            r["level"] = {"system": "SYS", "hlr": "HLR", "llr": "LLR"}[level]
            reqs[r["id"]] = r
    return reqs


def load_hazards():
    text = (ROOT / "docs" / "safety" / "FHA.md").read_text()
    return sorted(set(re.findall(r"^\| (HAZ-\d{2}) \|", text, re.M)))


def load_code_tags():
    """{function_label: [LLR ids]} from '// Implements:' lines in src/fsw."""
    tags = {}
    for f in sorted((ROOT / "src" / "fsw").glob("*.cpp")):
        lines = f.read_text().splitlines()
        for i, line in enumerate(lines):
            if "// Implements:" in line:
                sig = lines[i + 1].strip() if i + 1 < len(lines) else ""
                name = re.search(r"([\w:]+)\s*\(", sig)
                label = f"{f.name}::{name.group(1) if name else sig}"
                tags[label] = ID_RE.findall(line)
    return tags


def load_unit_tests():
    """{test_name: {'ids': [...], 'kind': Normal|Robustness}} from tests/unit."""
    tests = {}
    for f in sorted((ROOT / "tests" / "unit").glob("*.cpp")):
        lines = f.read_text().splitlines()
        for i, line in enumerate(lines):
            m = re.search(r"TEST\((\w+),\s*(TC_\d{3}_(Normal|Robustness)_\w+)\)", line)
            if m:
                tag = lines[i - 1] if i > 0 else ""
                ids = ID_RE.findall(tag) if "Verifies:" in tag else []
                tests[f"{m.group(1)}.{m.group(2)}"] = {"ids": ids, "kind": m.group(3), "file": f.name}
    return tests


def load_closed_loop_tests():
    """{function_name: {'ids': [...], 'procedures': [...]}} from pytest docstrings."""
    tests = {}
    for f in sorted((ROOT / "tests" / "closed_loop").glob("test_*.py")):
        text = f.read_text()
        for m in re.finditer(r'def (test_\w+)\(.*?\):\s*\n\s*"""(.*?)"""', text, re.S):
            doc = m.group(2)
            ver = re.search(r"Verifies:(.*)", doc)
            proc = re.search(r"Procedure:(.*)", doc)
            fms = re.search(r"FailureModes:(.*)", doc)
            tests[m.group(1)] = {"ids": ID_RE.findall(ver.group(1)) if ver else [],
                                 "procedures": re.findall(r"TP-\d{3}", proc.group(1)) if proc else [],
                                 "fms": FM_RE.findall(fms.group(1)) if fms else [],
                                 "kind": "ClosedLoop", "file": f.name}
    return tests


def load_results():
    """{name: 'pass'|'fail'|'skip'} from ctest and pytest JUnit XML (pytest params merged)."""
    results = {}
    for path in (ROOT / "build" / "default" / "junit.xml", ROOT / "build" / "pytest.xml"):
        if not path.exists():
            continue
        for tc in ET.parse(path).getroot().iter("testcase"):
            name = tc.get("name").split("[")[0]  # pytest parametrisations -> function name
            failed = tc.find("failure") is not None or tc.find("error") is not None or tc.get("status") == "fail"
            skipped = tc.find("skipped") is not None or tc.get("status") == "notrun"
            state = "fail" if failed else ("skip" if skipped else "pass")
            if results.get(name) != "fail":   # any failing parametrisation fails the function
                results[name] = state if results.get(name) in (None, "pass") else results[name]
    return results


def load_failure_modes():
    """FMEA failure modes: {FM id: {'what': equipment + failure, 'outside': bool, 'risks': [R ids]}}."""
    text = (ROOT / "docs" / "safety" / "FMEA.md").read_text()
    fms = {}
    for m in re.finditer(r"^\| (FM-\d{2}[a-z]?) \| ([^|]*) \| ([^|]*) \|", text, re.M):
        fms[m.group(1)] = {"what": f"{m.group(2).strip()}: {m.group(3).strip()}",
                           "outside": "outside the boundary" in m.group(2), "risks": []}
    for m in re.finditer(r"^\| (R-\d{2}) \| ([^|]*) \|", text, re.M):
        for fm in FM_RE.findall(m.group(2)):
            if fm in fms:
                fms[fm]["risks"].append(m.group(1))
    return fms


def fm_rows(fms, closed, results):
    """One row per failure mode: passing tests, residual risks and the disposition."""
    rows = []
    for fm, d in fms.items():
        tests = sorted(n for n, t in closed.items() if fm in t.get("fms", []))
        passing = [n for n in tests if results.get(n) == "pass"]
        disp = ("TESTED" if passing else "") + (" + RESIDUAL RISK" if d["risks"] else "")
        disp = disp.strip(" +") or ("OUTSIDE BOUNDARY" if d["outside"] else "GAP")
        rows.append({"fm": fm, "what": d["what"], "tests": "; ".join(f"{n} ({results.get(n, 'no result')})" for n in tests),
                     "risks": ", ".join(d["risks"]), "disposition": disp})
    return rows


def check_failure_modes(fms, closed, rows):
    errors = [f"C9 {r['fm']} has no passing test, no residual risk and is inside the boundary"
              for r in rows if r["disposition"] == "GAP"]
    for name, t in closed.items():
        for fm in t.get("fms", []):
            if fm not in fms:
                errors.append(f"C9 test {name} names unknown failure mode {fm}")
    return errors


def write_fm_matrix(rows, errors):
    md = ["# Fault-mode coverage matrix", "",
          "Generated by `tools/trace_matrix.py` (check C9, ER1-18). Do not edit by hand.", "",
          "| Failure mode | Equipment: failure | Closed-loop tests (result) | Residual risk | Disposition |",
          "|---|---|---|---|---|"]
    md += [f"| {r['fm']} | {r['what']} | {r['tests']} | {r['risks']} | {r['disposition']} |" for r in rows]
    md += ["", "## C9 gaps", ""] + ([f"- {e}" for e in errors] if errors else ["None."])
    (OUT / "fault_mode_matrix.md").write_text("\n".join(md) + "\n")


def load_review_evidence():
    ids = set()
    for f in (ROOT / "docs" / "reviews").glob("*.md"):
        ids.update(ID_RE.findall(f.read_text()))
    return ids


def check(reqs, hazards, code, unit, closed, results, reviews):
    errors = []
    tests = {**unit, **closed}
    # C1
    for h in hazards:
        if not any(h in r.get("hazards", []) for r in reqs.values() if r["level"] == "SYS"):
            errors.append(f"C1 {h} is not covered by any SYS requirement")
    # C2
    for r in reqs.values():
        for p in r["parents"]:
            if p not in reqs:
                errors.append(f"C2 {r['id']} has unknown parent {p}")
        if r["level"] != "SYS" and not r["derived"] and not r["parents"]:
            errors.append(f"C2 {r['id']} is not derived but has no parent")
    # C3
    for r in reqs.values():
        child = {"SYS": "HLR", "HLR": "LLR"}.get(r["level"])
        if child and not any(r["id"] in c["parents"] for c in reqs.values() if c["level"] == child):
            errors.append(f"C3 {r['id']} has no {child} child")
    # C4
    implemented = {i for ids in code.values() for i in ids}
    for r in reqs.values():
        if r["level"] == "LLR" and r["id"] not in implemented:
            errors.append(f"C4 {r['id']} is not implemented by any tagged function")
    for fn, ids in code.items():
        if not ids:
            errors.append(f"C4 {fn} has an empty Implements tag")
        for i in ids:
            if i not in reqs or reqs[i]["level"] != "LLR":
                errors.append(f"C4 {fn} implements unknown LLR {i}")
    # C5
    for name, t in tests.items():
        if not t["ids"]:
            errors.append(f"C5 test {name} has no requirement")
        for i in t["ids"]:
            if i not in reqs:
                errors.append(f"C5 test {name} names unknown requirement {i}")
    # C8
    for name in tests:
        key = name.split(".")[-1] if name in closed else name
        if key not in results:
            errors.append(f"C8 test {name} has no result (not run?)")
        elif results[key] != "pass":
            errors.append(f"C8 test {name} result: {results[key]}")
    # C6, C7
    for r in reqs.values():
        passing = [n for n, t in tests.items() if r["id"] in t["ids"] and results.get(n.split(".")[-1] if n in closed else n) == "pass"]
        if r["verification"] == "test" and not passing:
            errors.append(f"C6 {r['id']} has no passing test")
        if r["verification"] in ("inspection", "analysis") and r["id"] not in reviews:
            errors.append(f"C6 {r['id']} has no review/analysis record in docs/reviews")
        if r["level"] == "LLR":
            kinds = {unit[n]["kind"] for n in passing if n in unit}
            for k in ("Normal", "Robustness"):
                if k not in kinds:
                    errors.append(f"C7 {r['id']} has no passing {k} test")
    return errors


def build_rows(reqs, code, unit, closed, results):
    rows = []
    for rid in sorted(reqs, key=lambda x: ("SYS", "HLR", "LLR").index(x[:3]) * 1000 + int(x[4:])):
        r = reqs[rid]
        children = sorted(c["id"] for c in reqs.values() if rid in c["parents"])
        fns = sorted(fn for fn, ids in code.items() if rid in ids)
        tl = []
        for n, t in {**unit, **closed}.items():
            if rid in t["ids"]:
                key = n.split(".")[-1] if n in closed else n
                tl.append(f"{n.split('.')[-1]} ({results.get(key, 'no result')})")
        procs = sorted({p for n, t in closed.items() if rid in t["ids"] for p in t["procedures"]})
        ok = all("(pass)" in x for x in tl) and bool(tl)
        rows.append({"id": rid, "level": r["level"], "derived": "yes" if r["derived"] else "",
                     "hazards": ", ".join(r.get("hazards", [])), "parents": ", ".join(r["parents"]),
                     "children": ", ".join(children), "code": ", ".join(fns), "procedures": ", ".join(procs),
                     "tests": "; ".join(sorted(tl)), "verified": "VERIFIED" if ok else "NOT VERIFIED",
                     "status": r["status"]})
    return rows


def write_outputs(rows, hazards, reqs, errors, n_tests, n_results):
    OUT.mkdir(parents=True, exist_ok=True)
    with open(OUT / "trace_matrix.csv", "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0].keys()))
        w.writeheader()
        w.writerows(rows)
    verified = sum(r["verified"] == "VERIFIED" for r in rows)
    md = ["# Traceability matrix", "",
          "Generated by `tools/trace_matrix.py`. Do not edit by hand.", "",
          f"**Result: {'PASS' if not errors else 'FAIL'}.** {verified}/{len(rows)} requirements verified by "
          f"passing tests; {n_tests} requirement-based tests, {n_results} results read; {len(errors)} gap(s).", "",
          "## Hazards → SYS", "", "| Hazard | SYS requirements |", "|---|---|"]
    for h in hazards:
        md.append(f"| {h} | {', '.join(sorted(r['id'] for r in reqs.values() if h in r.get('hazards', []) and r['level'] == 'SYS'))} |")
    md += ["", "## Requirements", "",
           "| ID | Derived | Hazards | Parents | Children | Code | Procedures | Tests (result) | Verified | Req. status |",
           "|---|---|---|---|---|---|---|---|---|---|"]
    for r in rows:
        md.append("| " + " | ".join([r["id"], r["derived"], r["hazards"], r["parents"], r["children"],
                                      r["code"].replace("::", "&#58;&#58;"), r["procedures"],
                                      r["tests"], r["verified"], r["status"]]) + " |")
    md += ["", "## Gaps", ""] + ([f"- {e}" for e in errors] if errors else ["None."])
    (OUT / "trace_matrix.md").write_text("\n".join(md) + "\n")
    return verified


def main():
    reqs = load_requirements()
    hazards = load_hazards()
    code = load_code_tags()
    unit = load_unit_tests()
    closed = load_closed_loop_tests()
    results = load_results()
    reviews = load_review_evidence()
    fms = load_failure_modes()
    frows = fm_rows(fms, closed, results)
    fm_errors = check_failure_modes(fms, closed, frows)
    errors = check(reqs, hazards, code, unit, closed, results, reviews) + fm_errors
    rows = build_rows(reqs, code, unit, closed, results)
    verified = write_outputs(rows, hazards, reqs, errors, len(unit) + len(closed), len(results))
    write_fm_matrix(frows, fm_errors)
    print(f"trace: {len(hazards)} hazards, {len(reqs)} requirements, {len(code)} tagged functions, "
          f"{len(unit)} unit + {len(closed)} closed-loop tests, {len(results)} results")
    print(f"trace: {verified}/{len(rows)} requirements verified; "
          f"{sum(r['disposition'] != 'GAP' for r in frows)}/{len(frows)} failure modes dispositioned; "
          f"{len(errors)} gap(s)")
    for e in errors:
        print("  GAP", e)
    print(f"trace: wrote {OUT / 'trace_matrix.md'}, .csv and fault_mode_matrix.md")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
