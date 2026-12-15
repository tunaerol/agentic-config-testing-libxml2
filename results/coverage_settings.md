# Coverage under the four test settings

libxml2 2.15.4, library sources (`*.c` at the top level), gcovr 8.3. "Existing tests" are the 14 `make check` steps; "generated tests" are the AI-written programs in `tests/generated/` (all rounds). For an array, a line, branch or function is covered if **any** of its configurations executed it, and the total is everything compiled into at least one of them. Produced by `scripts/coverage_settings.py`.

## Main table

| # | Tests | Configurations | Line coverage | Branch coverage | Function coverage |
|---|---|---|---|---|---|
| 1 | Existing tests | default (1 config) | **65.7%** (42,480 / 64,609) | **54.5%** (30,421 / 55,854) | **92.0%** (2,530 / 2,751) |
| 2 | Existing + generated tests | default (1 config) | **75.1%** (48,516 / 64,609) | **62.7%** (35,040 / 55,854) | **94.9%** (2,612 / 2,751) |
| 3a | Existing tests | 2-way array (6 configs) | **65.8%** (42,538 / 64,675) | **54.5%** (30,441 / 55,884) | **91.9%** (2,533 / 2,755) |
| 3b | Existing tests | 3-way array (12 configs) | **65.8%** (42,543 / 64,675) | **54.5%** (30,446 / 55,884) | **91.9%** (2,533 / 2,755) |
| 4a | Existing + generated tests | 2-way array (6 configs) | **75.2%** (48,605 / 64,675) | **62.8%** (35,081 / 55,884) | **95.0%** (2,617 / 2,755) |
| 4b | Existing + generated tests | 3-way array (12 configs) | **75.2%** (48,607 / 64,675) | **62.8%** (35,084 / 55,884) | **95.0%** (2,617 / 2,755) |

## Same numbers on one common denominator

The totals above differ a little because each setting compiles a different set of code. Here every row is divided by everything compiled into any of the 19 builds (64,675 lines, 55,884 branches, 2,755 functions), so the rows can be compared directly.

| # | Tests | Configurations | Line | Branch | Function |
|---|---|---|---|---|---|
| 1 | Existing tests | default (1 config) | 65.7% | 54.4% | 91.8% |
| 2 | Existing + generated tests | default (1 config) | 75.0% | 62.7% | 94.8% |
| 3a | Existing tests | 2-way array (6 configs) | 65.8% | 54.5% | 91.9% |
| 3b | Existing tests | 3-way array (12 configs) | 65.8% | 54.5% | 91.9% |
| 4a | Existing + generated tests | 2-way array (6 configs) | 75.2% | 62.8% | 95.0% |
| 4b | Existing + generated tests | 3-way array (12 configs) | 75.2% | 62.8% | 95.0% |

## Single configurations inside each array

Coverage of one configuration at a time (min / mean / max over the rows of the array). Turning options off removes code, so a single configuration reaches less than the default build.

| # | Tests | Configurations | Line min / mean / max | Branch min / mean / max | Function min / mean / max |
|---|---|---|---|---|---|
| 3a | Existing tests | 2-way array (6 configs) | 58.3 / 61.7 / 64.8 | 46.4 / 50.0 / 53.5 | 89.7 / 91.0 / 92.0 |
| 3b | Existing tests | 3-way array (12 configs) | 59.5 / 62.2 / 65.3 | 47.7 / 50.6 / 54.0 | 90.2 / 91.1 / 92.0 |
| 4a | Existing + generated tests | 2-way array (6 configs) | 72.4 / 73.5 / 74.7 | 59.0 / 60.6 / 62.2 | 94.6 / 95.0 / 95.3 |
| 4b | Existing + generated tests | 3-way array (12 configs) | 72.9 / 73.7 / 74.8 | 59.7 / 60.9 / 62.4 | 94.7 / 95.0 / 95.3 |

## What each step adds (covered items)

| Step | Lines | Branches | Functions |
|---|---|---|---|
| Generated tests, default build (1 → 2) | +6,036 | +4,619 | +82 |
| 2-way array instead of default, existing tests (1 → 3a) | +58 | +20 | +3 |
| 3-way array instead of default, existing tests (1 → 3b) | +63 | +25 | +3 |
| 3-way instead of 2-way, existing tests (3a → 3b) | +5 | +5 | +0 |
| Generated tests on the 2-way array (3a → 4a) | +6,067 | +4,640 | +84 |
| Generated tests on the 3-way array (3b → 4b) | +6,064 | +4,638 | +84 |
| 3-way instead of 2-way, all tests (4a → 4b) | +2 | +3 | +0 |
| Everything vs. setting 1 (1 → 4b) | +6,127 | +4,663 | +87 |

## What round 3 (option-interaction tests) adds

Same union, with the generated tests of rounds 1–2 and of rounds 1–3 (reports kept between the runs).

| # | Configurations | Lines, 1–2 → 1–3 | Branches, 1–2 → 1–3 | Functions, 1–2 → 1–3 |
|---|---|---|---|---|
| 2 | default (1 config) | 69.8% → **69.9%** (+73) | 57.7% → **57.7%** (+45) | 93.5% → **93.6%** (+3) |
| 4a | 2-way array (6 configs) | 69.8% → **69.9%** (+92) | 57.7% → **57.8%** (+55) | 93.5% → **93.6%** (+4) |
| 4b | 3-way array (12 configs) | 69.8% → **69.9%** (+92) | 57.7% → **57.8%** (+55) | 93.5% → **93.6%** (+4) |

## What round 4 (coverage-directed, second pass) adds

Same union, with the generated tests of rounds 1–3 and of rounds 1–4 (reports kept between the runs).

| # | Configurations | Lines, 1–3 → 1–4 | Branches, 1–3 → 1–4 | Functions, 1–3 → 1–4 |
|---|---|---|---|---|
| 2 | default (1 config) | 69.9% → **75.1%** (+3,375) | 57.7% → **62.7%** (+2,785) | 93.6% → **94.9%** (+38) |
| 4a | 2-way array (6 configs) | 69.9% → **75.2%** (+3,369) | 57.8% → **62.8%** (+2,782) | 93.6% → **95.0%** (+38) |
| 4b | 3-way array (12 configs) | 69.9% → **75.2%** (+3,369) | 57.8% → **62.8%** (+2,782) | 93.6% → **95.0%** (+38) |

## Notes

- Branch keys are (file, line, branch index on that line). Function keys are (file, function name).
- The native-suite numbers come from the second native run of each configuration (the one the generated tests were added to); run-to-run variation is at most 5 lines per configuration (see `docs/method.md`).
- Configurations with an option turned off compile less code, so the union over an array has a slightly larger total than the default build alone.
- The few lines the arrays reach beyond the default build are mostly in `xmlIO.c` and the parser input code (compressed input, ZLIB is off by default) and in `threads.c` / `globals.c` (the THREADS-off code paths). The 2-way vs. 3-way difference (+5 lines, +2 with all tests) is within the run-to-run variation, so on coverage the two arrays are equal; the 3-way array's advantage is the extra failure it exposes (README section 4, finding 3).
