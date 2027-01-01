#!/usr/bin/env python3
"""Plays every one of the 32768 codes against the strategy file. Independent of the C++ search code."""
import sys, itertools
from collections import Counter
tree = {}
for line in open(sys.argv[1]):
    path, guess = line.rstrip("\n").split(":")
    tree[tuple(path.split())] = tuple(int(c) for c in guess)
def answer(g, s):
    black = sum(a == b for a, b in zip(g, s))
    common = sum((Counter(g) & Counter(s)).values())
    return f"{black}{common - black}"
hist = Counter()
for secret in itertools.product(range(8), repeat=5):
    path = ()
    for turn in range(1, 8):
        g = tree[path]
        if g == secret:
            hist[turn] += 1
            break
        path += (answer(g, secret),)
    else:
        sys.exit(f"FAIL: {secret} not named within 7 guesses")
print("all", sum(hist.values()), "codes named; guesses used:", dict(sorted(hist.items())))
