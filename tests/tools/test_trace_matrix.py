"""Tool tests for tools/trace_matrix.py (TQ_nnn). Not requirement-based tests of the FSW.

trace_matrix.py automates a verification activity, and the project does not qualify it
(PSAC gap 2). These tests are the minimum confidence measure: each plants one specific
gap in a scratch copy of the repository and checks that the tool reports it and exits
non-zero. A tool that can only say PASS proves nothing.

Prerequisite: ctest and pytest results exist (build/default/junit.xml, build/pytest.xml).
"""
import importlib.util
import re
import shutil
from pathlib import Path

import pytest

REPO = Path(__file__).resolve().parents[2]
COPY = ["requirements", "docs/safety", "docs/reviews", "src/fsw", "tests/unit", "tests/closed_loop",
        "build/default/junit.xml", "build/pytest.xml"]


@pytest.fixture
def repo(tmp_path):
    for item in COPY:
        src = REPO / item
        if not src.exists():
            pytest.skip(f"{item} missing: run ctest and pytest first")
        dst = tmp_path / item
        dst.parent.mkdir(parents=True, exist_ok=True)
        if src.is_dir():
            shutil.copytree(src, dst, ignore=shutil.ignore_patterns("__pycache__", "scenarios"))
        else:
            shutil.copy(src, dst)
    return tmp_path


def run_tool(root):
    spec = importlib.util.spec_from_file_location("trace_matrix", REPO / "tools" / "trace_matrix.py")
    tm = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(tm)
    tm.ROOT, tm.OUT = root, root / "build" / "trace"
    code = tm.main()
    report = (root / "build" / "trace" / "trace_matrix.md").read_text()
    return code, report


def edit(path, old, new):
    text = path.read_text()
    assert old in text, f"anchor not found in {path}"
    path.write_text(text.replace(old, new, 1))


def test_TQ_001_baseline_passes(repo):
    code, report = run_tool(repo)
    assert code == 0 and "Result: PASS" in report


def test_TQ_002_test_without_requirement_fails(repo):
    edit(repo / "tests/unit/test_validation.cpp", "// Verifies: LLR-002\nTEST(Validation, TC_003",
         "// (tag removed)\nTEST(Validation, TC_003")
    code, report = run_tool(repo)
    assert code == 1
    assert "C5 test Validation.TC_003_Normal_q_in_range_inside_full_scale has no requirement" in report
    assert "C7 LLR-002 has no passing Normal test" in report


def test_TQ_003_unknown_llr_in_code_tag_fails(repo):
    edit(repo / "src/fsw/validation.cpp", "// Implements: LLR-002", "// Implements: LLR-999")
    code, report = run_tool(repo)
    assert code == 1
    assert "implements unknown LLR LLR-999" in report
    assert "C4 LLR-002 is not implemented by any tagged function" in report


def test_TQ_004_failing_test_result_fails(repo):
    junit = repo / "build/default/junit.xml"
    text = junit.read_text()
    m = re.search(r'(<testcase name="Validation\.TC_001_Normal_is_finite_accepts_finite_values"[^>]*status=")run(")', text)
    assert m, "test case not found in junit.xml"
    junit.write_text(text[:m.start()] + m.group(1) + "fail" + m.group(2) + text[m.end():])
    code, report = run_tool(repo)
    assert code == 1
    assert "C8 test Validation.TC_001_Normal_is_finite_accepts_finite_values result: fail" in report


def test_TQ_005_uncovered_hazard_fails(repo):
    edit(repo / "requirements/system.yaml", "hazards: [HAZ-07]", "hazards: []")
    code, report = run_tool(repo)
    assert code == 1
    assert "C1 HAZ-07 is not covered by any SYS requirement" in report


def test_TQ_006_hlr_without_llr_child_fails(repo):
    edit(repo / "requirements/llr.yaml", "parents: [HLR-013]", "parents: [HLR-012]")
    code, report = run_tool(repo)
    assert code == 1
    assert "C3 HLR-013 has no LLR child" in report


def test_TQ_007_requirement_without_test_fails(repo):
    p = repo / "tests/closed_loop/test_scenarios.py"
    edit(p, "    Verifies: HLR-004\n", "    Verifies: HLR-008\n")
    code, report = run_tool(repo)
    assert code == 1
    assert "C6 HLR-004 has no passing test" in report


def test_TQ_008_failure_mode_without_test_or_residual_risk_fails(repo):
    edit(repo / "tests/closed_loop/test_scenarios.py", "FailureModes: FM-01, FM-02a\n", "FailureModes: FM-01\n")
    code, report = run_tool(repo)
    assert code == 1
    assert "C9 FM-02a has no passing test, no residual risk and is inside the boundary" in report
    matrix = (repo / "build/trace/fault_mode_matrix.md").read_text()
    assert "| FM-02a |" in matrix and "| GAP |" in matrix


def test_TQ_009_unknown_failure_mode_tag_fails(repo):
    edit(repo / "tests/closed_loop/test_scenarios.py", "    FailureModes: FM-09\n", "    FailureModes: FM-99\n")
    code, report = run_tool(repo)
    assert code == 1
    assert "C9 test test_tp012_feedback_bias_nuisance_fallback names unknown failure mode FM-99" in report
