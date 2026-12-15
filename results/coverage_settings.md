# Coverage under the four test settings

libxml2 2.15.4, library sources (`*.c` at the top level), gcovr 8.3. "Existing tests" are the 14 `make check` steps; "generated tests" are the 23 AI-written programs in `tests/generated/` (rounds 1 and 2). For an array, a line, branch or function is covered if **any** of its configurations executed it, and the total is everything compiled into at least one of them. Produced by `scripts/coverage_settings.py`.

## Main table

| # | Tests | Configurations | Line coverage | Branch coverage | Function coverage |
|---|---|---|---|---|---|
| 1 | Existing tests | default (1 config) | **65.7%** (42,480 / 64,609) | **54.5%** (30,421 / 55,854) | **92.0%** (2,530 / 2,751) |
| 2 | Existing + generated tests | default (1 config) | **69.8%** (45,068 / 64,609) | **57.7%** (32,210 / 55,854) | **93.5%** (2,571 / 2,751) |
| 3a | Existing tests | 2-way array (6 configs) | **65.8%** (42,538 / 64,675) | **54.5%** (30,441 / 55,884) | **91.9%** (2,533 / 2,755) |
| 3b | Existing tests | 3-way array (12 configs) | **65.8%** (42,543 / 64,675) | **54.5%** (30,446 / 55,884) | **91.9%** (2,533 / 2,755) |
| 4a | Existing + generated tests | 2-way array (6 configs) | **69.8%** (45,144 / 64,675) | **57.7%** (32,244 / 55,884) | **93.5%** (2,575 / 2,755) |
| 4b | Existing + generated tests | 3-way array (12 configs) | **69.8%** (45,146 / 64,675) | **57.7%** (32,247 / 55,884) | **93.5%** (2,575 / 2,755) |

## Same numbers on one common denominator

The totals above differ a little because each setting compiles a different set of code. Here every row is divided by everything compiled into any of the 19 builds (64,675 lines, 55,884 branches, 2,755 functions), so the rows can be compared directly.

| # | Tests | Configurations | Line | Branch | Function |
|---|---|---|---|---|---|
| 1 | Existing tests | default (1 config) | 65.7% | 54.4% | 91.8% |
| 2 | Existing + generated tests | default (1 config) | 69.7% | 57.6% | 93.3% |
| 3a | Existing tests | 2-way array (6 configs) | 65.8% | 54.5% | 91.9% |
| 3b | Existing tests | 3-way array (12 configs) | 65.8% | 54.5% | 91.9% |
| 4a | Existing + generated tests | 2-way array (6 configs) | 69.8% | 57.7% | 93.5% |
| 4b | Existing + generated tests | 3-way array (12 configs) | 69.8% | 57.7% | 93.5% |

## Single configurations inside each array

Coverage of one configuration at a time (min / mean / max over the rows of the array). Turning options off removes code, so a single configuration reaches less than the default build.

| # | Tests | Configurations | Line min / mean / max | Branch min / mean / max | Function min / mean / max |
|---|---|---|---|---|---|
| 3a | Existing tests | 2-way array (6 configs) | 58.3 / 61.7 / 64.8 | 46.4 / 50.0 / 53.5 | 89.7 / 91.0 / 92.0 |
| 3b | Existing tests | 3-way array (12 configs) | 59.5 / 62.2 / 65.3 | 47.7 / 50.6 / 54.0 | 90.2 / 91.1 / 92.0 |
| 4a | Existing + generated tests | 2-way array (6 configs) | 65.4 / 67.5 / 69.1 | 51.8 / 54.5 / 56.9 | 92.5 / 93.3 / 94.1 |
| 4b | Existing + generated tests | 3-way array (12 configs) | 66.5 / 67.7 / 69.2 | 52.8 / 54.9 / 57.1 | 92.4 / 93.2 / 94.0 |

## What each step adds (covered items)

| Step | Lines | Branches | Functions |
|---|---|---|---|
| Generated tests, default build (1 → 2) | +2,588 | +1,789 | +41 |
| 2-way array instead of default, existing tests (1 → 3a) | +58 | +20 | +3 |
| 3-way array instead of default, existing tests (1 → 3b) | +63 | +25 | +3 |
| 3-way instead of 2-way, existing tests (3a → 3b) | +5 | +5 | +0 |
| Generated tests on the 2-way array (3a → 4a) | +2,606 | +1,803 | +42 |
| Generated tests on the 3-way array (3b → 4b) | +2,603 | +1,801 | +42 |
| 3-way instead of 2-way, all tests (4a → 4b) | +2 | +3 | +0 |
| Everything vs. setting 1 (1 → 4b) | +2,666 | +1,826 | +45 |

## Notes

- Branch keys are (file, line, branch index on that line). Function keys are (file, function name).
- The native-suite numbers come from the second native run of each configuration (the one the generated tests were added to); run-to-run variation is at most 5 lines per configuration (see `docs/method.md`).
- Configurations with an option turned off compile less code, so the union over an array has a slightly larger total than the default build alone.
- The few lines the arrays reach beyond the default build are mostly in `xmlIO.c` and the parser input code (compressed input, ZLIB is off by default) and in `threads.c` / `globals.c` (the THREADS-off code paths). The 2-way vs. 3-way difference (+5 lines, +2 with all tests) is within the run-to-run variation, so on coverage the two arrays are equal; the 3-way array's advantage is the extra failure it exposes (README section 4, finding 3).
