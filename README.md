# Super Mastermind needs seven guesses

[![DOI](https://zenodo.org/badge/github/1520422647.svg)](https://doi.org/10.5281/zenodo.25864681)

Super Mastermind is the larger version of the code-breaking board game: a secret of **5 positions and 8 colours**,
32,768 possible codes. How many guesses does a perfect player need in the worst case?

**Exactly 7.** A strategy with at most 7 guesses exists, and no strategy can promise 6. The winning guess is counted.

## What is new and what is not
* **7 are enough is not new.** G. Ville, *An optimal Mastermind (4,7) strategy and more results in the expected case*,
  [arXiv:1305.1010](https://arxiv.org/abs/1305.1010) (2013), Table 5, lists two simple strategies for this game with
  worst case 7. [mikemag/Mastermind](https://github.com/mikemag/Mastermind) reports the same for other strategies.
* **6 are not enough** is, as far as we found, new. The exact values in print stop earlier for five positions: Jäger and
  Peczarski, *The number of pessimistic guesses in Generalized Mastermind*, Information Processing Letters 109 (2009),
  give them up to 5 colours. We searched the web, arXiv and GitHub and found no statement of this lower bound. A search
  cannot prove that there is none.

## Check it yourself
You need Python 3.10 or newer and g++. No special processor is needed. Run in this folder:

    python check.py          (about 2 minutes: 40 of the 1,719 cases are solved again)
    python check.py --full   (all cases, 10 to 30 minutes on a desktop PC)

The last lines must say `ALL CHECKS PASSED`.

[PROOF.md](PROOF.md) explains the argument.

## Files
| file | what it is |
|---|---|
| `strategy7.txt` | the 7-guess strategy: `answers so far (black white):next guess` |
| `certificate6.txt` | the 1,719 cases showing that 6 guesses are not enough |
| `check.py` | runs the checks |
| `check_strategy.py` | plays the strategy against all 32,768 codes |
| `coverage_codex.py` | checks that the cases cover every first and second guess (by OpenAI Codex) |
| `solver_codex.cpp` | independent solver for the cases (by OpenAI Codex); used by `check.py` |
| `verify_lower.cpp` | a second checker of the cases (by Claude); slow without AVX-512 (hours) |
| `refute.cpp`, `mm.h`, `tree.cpp` | the programs that produced the certificate and the strategy; need AVX-512 |

## How AI was used
This repository was developed under my direction with extensive assistance from two AI systems.

* **Claude (Anthropic)** wrote the search programs, found the strategy and the certificate, wrote `verify_lower.cpp`
  and `check.py`, searched for earlier results and drafted the texts. A second Claude session reviewed the work and
  found that the upper bound 7 was already published.
* **OpenAI Codex** reviewed the work, wrote its own solver and coverage check (`solver_codex.cpp`,
  `coverage_codex.py`), which share no code with Claude's, confirmed all 1,719 cases, and found defects in the input
  handling of `verify_lower.cpp` that were then corrected.
* **I** chose to work on this problem, had Codex check the work, and decided what to publish.

I read the statement and the proof, ran the checks and looked through the code. I did not verify every step of the proof myself. I take full responsibility for this repository.

## What has and has not been checked
All 1,719 cases were confirmed by three programs: the search that produced them, `verify_lower.cpp` and
`solver_codex.cpp`. The `verify_lower.cpp` published here differs from the version run on all cases only in how it
reads its input; the new version was run on a sample. There is no machine-checked formal proof.
**No mathematician has reviewed this work.**
