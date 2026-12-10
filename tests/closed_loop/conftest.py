"""Closed-loop test harness: runs the C++ sim on a scenario and loads its CSV log.

The sim executable is built by CMake (default preset). Logs go to build/closed_loop/,
and measured values recorded with `metrics` go to build/closed_loop/metrics.json, which
the report generator reads.
"""
import csv
import json
import math
import os
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[2]
SIM = Path(os.environ.get("AEROVV_SIM", ROOT / "build/default/src/sim/aerovv_sim"))
SCENARIOS = Path(__file__).resolve().parent / "scenarios"
OUT = ROOT / "build/closed_loop"

# Flight-software constants under test (src/fsw/config.hpp); duplicated here on purpose:
# a test must not take its expected values from the code under test.
T = 0.01
DE_TRIM = -0.1343
DE_MAX = 0.7854
DEGRADED_LIMIT = 0.07538
MISCOMPARE_THRESHOLD = 0.10      # CR-003
MISCOMPARE_FRAMES = 4            # CR-003
ACTUATOR_MODEL_GAIN = 0.55754    # CR-003, HLR-020 / LLR-024
CMD_RATE_STEP = 0.03554          # CR-006, SYS-015 / HLR-027
ACTUATOR_RATE_MIN = 6.159986     # CR-006, sim actuator slew allocation (rad/s)
TOL_HOLD = math.radians(0.5)       # SYS-001 / SYS-003
NORMAL, DEGRADED, FALLBACK = 0, 1, 2
SRC_NONE, SRC_Q, SRC_THETA, SRC_ELEV = 0, 1, 2, 3

_METRICS = {}


class Log:
    """Column-oriented view of a sim CSV log."""

    def __init__(self, path):
        with open(path) as f:
            rows = list(csv.DictReader(f))
        self.n = len(rows)
        for key in rows[0]:
            conv = int if key in ("q_valid", "q_seq", "theta_valid", "mode", "fault_source",
                                  "disp_pitch_valid", "disp_pitch_fail") else float
            setattr(self, key, [conv(r[key]) for r in rows])

    def idx(self, t):
        """Frame index at time t (frames are every 0.01 s from 0)."""
        return int(round(t / T))

    def between(self, t0, t1):
        return range(self.idx(t0), min(self.idx(t1), self.n - 1) + 1)


@pytest.fixture
def run_scenario():
    if not SIM.exists():
        pytest.fail(f"sim executable not found: {SIM} (build with: cmake --build --preset default)")
    OUT.mkdir(parents=True, exist_ok=True)

    def _run(name):
        scenario = SCENARIOS / f"{name}.json"
        out = OUT / f"{name}.csv"
        subprocess.run([str(SIM), str(scenario), str(out)], check=True)
        return Log(out)

    return _run


@pytest.fixture
def metrics(request):
    """Record measured values for the report: metrics['key'] = value."""
    d = {}
    yield d
    _METRICS[request.node.name] = d


def pytest_sessionfinish(session, exitstatus):
    if _METRICS:
        OUT.mkdir(parents=True, exist_ok=True)
        path = OUT / "metrics.json"
        old = json.loads(path.read_text()) if path.exists() else {}
        old.update(_METRICS)
        path.write_text(json.dumps(old, indent=2, sort_keys=True))
