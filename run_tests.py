#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Run every test in tests/ with one command: python3 run_tests.py"""
import subprocess, sys, glob, os
here = os.path.dirname(os.path.abspath(__file__))
bad = 0
for t in sorted(glob.glob(os.path.join(here, "tests", "test_*.py"))):
    r = subprocess.run([sys.executable, "-B", t], capture_output=True, text=True)
    print(os.path.basename(t), "OK" if r.returncode == 0 else "FAILED")
    if r.returncode:
        bad += 1
        print(r.stdout[-800:], r.stderr[-800:])
print("all tests passed" if not bad else f"{bad} test file(s) failed")
sys.exit(1 if bad else 0)
