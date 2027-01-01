#!/usr/bin/env python3
"""Checks both halves of the claim "Super Mastermind needs exactly 7 guesses".

    python check.py          about 2 minutes: everything except that only 40 of the 1,719 cases are solved again
    python check.py --full   solves all 1,719 cases again (10 to 30 minutes on a desktop PC)

Needs Python 3.10+ and g++ (C++17). No special processor instructions are needed. Do not run Python with -O.
"""
import concurrent.futures, os, random, subprocess, sys, tempfile, time
from pathlib import Path

if not __debug__:
    sys.exit("run without -O: the checks use assert")
here = Path(__file__).resolve().parent
full = sys.argv[1:] == ["--full"]
if sys.argv[1:] and not full:
    sys.exit(__doc__)
start = time.time()


def run(*cmd):
    p = subprocess.run([str(c) for c in cmd], cwd=here, capture_output=True, text=True)
    if p.returncode:
        sys.exit(f"FAILED (exit {p.returncode}): {' '.join(map(str, cmd))}\n{p.stdout[-2000:]}{p.stderr[-2000:]}")
    return p.stdout


print("1. the 7-guess strategy, played against all codes ...", flush=True)
print("  ", run(sys.executable, "check_strategy.py", "strategy7.txt").strip(), flush=True)

print("2. the certificate covers every first and second guess (about a minute) ...", flush=True)
run(sys.executable, "coverage_codex.py", here)
print("   ok", flush=True)

sizes = [row.split()[6] for row in (here / "certificate6.txt").read_text().splitlines()]
assert len(sizes) == 1719


def confirm(output, wanted):
    """Every wanted case must be reported once, with the right size, as not solvable in 4 guesses."""
    got = [row.split() for row in output.splitlines() if row[:1].isdigit()]
    assert [int(r[0]) for r in got] == wanted, "solver did not report the cases asked for"
    for r in got:
        assert r[1:6] == ["size", sizes[int(r[0]) - 1], "d", "4", "NO"], " ".join(r)


with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "solver.exe"
    print("3. building the solver ...", flush=True)
    extra = ["-Wa,-muse-unaligned-vector-move"] if sys.platform == "win32" else []
    run("g++", "-O3", "-march=native", "-std=c++17", *extra, "solver_codex.cpp", "-o", exe)

    # The solver must be able to say yes: two sets that are solvable.
    controls = [r.split() for r in run(exe, "certificate6.txt", "-2", "-4").splitlines() if r.startswith("-")]
    assert [r[5] for r in controls] == ["YES", "YES"], "positive controls failed"
    print("   it finds the two solvable control sets solvable", flush=True)

    workers = min(4, os.cpu_count() or 1)
    if full:
        jobs = [(["batch", str(i), str(workers)], list(range(i, 1720, workers))) for i in range(1, workers + 1)]
    else:
        pick = sorted(random.Random(2026).sample(range(1, 1720), 40))
        jobs = [([str(n) for n in pick[i::workers]], pick[i::workers]) for i in range(workers)]
    print(f"4. solving {'all 1,719' if full else '40 sampled'} cases with {workers} processes ...", flush=True)
    with concurrent.futures.ThreadPoolExecutor(workers) as pool:
        outputs = pool.map(lambda job: run(exe, "certificate6.txt", *job[0]), jobs)
        for output, (_, wanted) in zip(outputs, jobs):
            confirm(output, wanted)

print(f"\nALL CHECKS PASSED in {time.time() - start:.0f} s")
print("All 1,719 cases confirmed." if full else "40 of the 1,719 cases solved again; use --full for all of them.")
