# Why 7 guesses are needed, and why 7 are enough

## The game
The secret is one of 8^5 = 32,768 codes: five positions, eight colours (written 0 to 7), repeats allowed. Every guess
is answered with two numbers: black (right colour, right position) and white (right colour, wrong position). A guess
may be any of the 32,768 codes, also one that earlier answers have already ruled out. The guess that names the secret
counts.

## 7 guesses are enough
`strategy7.txt` says what to guess after every sequence of answers. `check_strategy.py` plays it against every secret.
All are named within 7 guesses. Codes needing 1, 2, 3, 4, 5, 6, 7 guesses: 1, 8, 102, 1490, 11213, 18442, 1512.

This upper bound is not new (see the README).

## 6 guesses are not enough
The answerer need not fix the secret in advance. It is enough to show that, whatever the guesser does, the answers can
be chosen so that 6 guesses do not suffice. The answers stay consistent with at least one secret, so for every strategy
there is a secret that beats it.

    first guess g1        one of 7 kinds:  00000 00001 00011 00012 00112 00123 01234
         |
      answer 1            we choose it (one fixed answer for each kind)
         |
    second guess g2       every possibility, up to symmetry
         |
      answer 2            we choose it (depends on g2)
         |
    remaining codes       cannot all be named with 4 more guesses:  2 + 4 = 6 is too few

**Symmetry.** Reordering the positions and renaming the colours changes no answer. So a first guess matters only
through how often its colours repeat: 5, 4+1, 3+2, 3+1+1, 2+2+1, 2+1+1+1, 1+1+1+1+1. After g1, two second guesses that
are exchanged by a symmetry keeping g1 unchanged are equivalent.

**The certificate.** `certificate6.txt` has 1,719 lines `g1 black white g2 black white size`. Each says: after these two
guesses and answers, `size` codes remain, and they cannot all be named with 4 more guesses.

| first guess | chosen answer (black, white) | codes left | second guesses up to symmetry |
|---|---|---|---|
| 00000 | 0, 0 | 16807 | 19 |
| 00001 | 0, 1 | 7926 | 103 |
| 00011 | 0, 0 | 7776 | 146 |
| 00012 | 0, 1 | 7960 | 315 |
| 00112 | 0, 1 | 7105 | 387 |
| 00123 | 0, 2 | 7051 | 579 |
| 01234 | 0, 2 | 7070 | 170 |

`coverage_codex.py` checks that the 7 kinds are all there, that the second guesses listed for each cover all 32,768
codes under the symmetries, and that the sizes are right.

**Each line** is then a finite statement, settled by exhaustive search. A set S can be named with d guesses if it is
empty, or some guess g exists such that, for every answer other than "all black", the codes of S giving that answer can
be named with d-1 guesses. The search uses one counting bound to skip hopeless branches: there are at most 19 answers
besides "all black" (4 black with 1 white cannot occur), so d guesses can name at most 1, 20, 381, 7240 codes for
d = 1, 2, 3, 4. Three programs do this search: `refute.cpp` (which produced the certificate), `verify_lower.cpp` and
`solver_codex.cpp`.
