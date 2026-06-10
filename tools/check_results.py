#!/usr/bin/env python3
"""Aggregate Lua test result files into a truthful exit code.

FCEUX's own exit code says nothing about test outcomes, so each Lua test
writes build/test-results/<name>.txt ending in 'RESULT: PASS'. A missing
file means the test hung or crashed before finish().

Usage: check_results.py <results_dir> <tests_dir>
"""

import glob
import os
import sys


def main():
    if len(sys.argv) != 3:
        print("usage: check_results.py <results_dir> <tests_dir>", file=sys.stderr)
        sys.exit(2)
    results_dir, tests_dir = sys.argv[1], sys.argv[2]

    tests = sorted(
        os.path.basename(t)[:-4] for t in glob.glob(os.path.join(tests_dir, "test_*.lua"))
    )
    if not tests:
        print(f"no test_*.lua found in {tests_dir}", file=sys.stderr)
        sys.exit(2)

    failed = []
    for name in tests:
        path = os.path.join(results_dir, name + ".txt")
        if not os.path.exists(path):
            print(f"FAIL {name}: no result file (hung or crashed before finish())")
            failed.append(name)
            continue
        lines = open(path).read().splitlines()
        verdict = next((l for l in lines if l.startswith("RESULT: ")), None)
        if verdict == "RESULT: PASS":
            print(f"PASS {name}")
        else:
            print(f"FAIL {name}:")
            for l in lines:
                if l.startswith("FAIL") or l.startswith("RESULT"):
                    print(f"  {l}")
            failed.append(name)

    print(f"\n{len(tests) - len(failed)}/{len(tests)} tests passed")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
