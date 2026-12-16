<div align="center">

# Agentic Config Testing · libxml2

**Does testing more configurations, and adding AI-written tests, reach code and bugs that a program's
own tests miss on the default build?**

ENS 491/492 Graduation Project · Sabancı University · Project #516

[1. Goal](#1-goal-and-system) ·
[2. Method](#2-method) ·
[3. The four settings](#3-results-the-four-coverage-settings) ·
[4. AI-generated tests](#4-how-the-ai-generated-tests-raised-coverage) ·
[5. Bugs found](#5-bugs-found) ·
[6. Conclusions](#6-conclusions) ·
[7. Reproduce](#7-how-to-reproduce)

</div>

---

## 1. Goal and system

We first ran this study on SQLite ([mertkilic07/agentic-config-testing](https://github.com/mertkilic07/agentic-config-testing)).
Here we repeat it on a second system, **libxml2 2.15.4**, the XML library used by xmllint, libxslt, PHP
and Python's lxml. We also add a second covering array, of strength 3.

libxml2 is built with on/off configuration options. We study six of them:

| Option | What it adds | Default |
|---|---|:-:|
| `XPATH` | XPath queries | on |
| `HTML` | HTML parser and serializer | on |
| `SCHEMAS` | XML Schema and Relax NG validation | on |
| `VALID` | DTD validation | on |
| `ZLIB` | gzip-compressed input and output | off |
| `THREADS` | thread support | on |

Six on/off options give 2⁶ = **64 possible configurations**. Testing all of them is expensive, so we
use covering arrays.

## 2. Method

### Configurations

| Name | What it is | Configurations |
|---|---|--:|
| **Default** | the build you get with no options (the table above) | 1 |
| **2-way covering array** | every on/off combination of every **pair** of options appears in at least one row | 6 |
| **3-way covering array** | every on/off combination of every **triple** of options appears in at least one row | 12 |

<details>
<summary>The two arrays, row by row</summary>

**2-way** ([csv](configs/libxml2-2way.csv)): 60 of 60 pairs covered.

| Row | XPATH | HTML | SCHEMAS | VALID | ZLIB | THREADS |
|---|:-:|:-:|:-:|:-:|:-:|:-:|
| 2w-01 | on | off | on | on | on | on |
| 2w-02 | off | on | on | off | off | off |
| 2w-03 | on | on | off | off | off | on |
| 2w-04 | on | on | off | on | on | off |
| 2w-05 | off | off | off | off | on | on |
| 2w-06 | off | off | off | on | off | off |

**3-way** ([csv](configs/libxml2-3way.csv)): 160 of 160 triples covered (the 2-way array covers only 112).

| Row | XPATH | HTML | SCHEMAS | VALID | ZLIB | THREADS |
|---|:-:|:-:|:-:|:-:|:-:|:-:|
| 3w-01 | on | on | on | off | on | off |
| 3w-02 | off | on | on | on | off | on |
| 3w-03 | off | off | off | on | on | off |
| 3w-04 | on | off | off | off | off | on |
| 3w-05 | off | on | off | off | off | off |
| 3w-06 | on | on | off | on | on | on |
| 3w-07 | on | off | on | on | off | off |
| 3w-08 | off | off | off | on | off | on |
| 3w-09 | off | off | on | off | on | on |
| 3w-10 | on | on | on | off | off | on |
| 3w-11 | off | on | on | on | on | off |
| 3w-12 | on | off | off | off | on | off |

How the arrays were generated: [models/README.md](models/README.md).
</details>

### Constraints

**Constraints** are option combinations that are not allowed. **There are none:** no two of the 6
options exclude each other, so every row of both arrays can be built, and we confirmed every option
after every build.

**Silent constraints** are settings that `configure` changes on its own, with no error and at most a
warning. Turning off one of our options also changes options **outside** the model:

| When we set | `configure` also does | Effect in this study |
|---|---|---|
| `XPATH` off | turns off c14n, schematron and XPointer, with no message | XInclude `xpointer()` includes nothing (bug 2) |
| `SCHEMAS` off | turns off Relax NG, with no message | Relax NG exists only in rows with SCHEMAS on |
| `SCHEMAS` on | forces regexps and pattern on | none (both are on by default) |

Source: `configure.ac` of libxml2 2.15.4. Each run records the full list of features that were built
in `results/runs/<config>/features.txt`. More detail: [models/README.md](models/README.md).

### Test suites

| Suite | Programs | Test cases / checks | Lines of test code |
|---|--:|--:|--:|
| **Existing tests:** libxml2's own `make check` | 14 | 5,430 test cases ¹ | 14,230 ² |
| **Generated tests:** written by the AI in four rounds ([tests/generated](tests/generated/)) | 40 | 1,137 checks ³ | 5,358 |

¹ Counted by `runtest` (3,910), `runsuite` (1,471) and `testrecurse` (49). The other programs (for
example `testapi`, which calls every public function) report only pass or fail.
² C source of the test programs only; libxml2's test input and expected-output files are not counted.
³ A check is one assertion with an expected result. Some checks need an option, so one configuration
runs fewer of them (1,117 on the default build).

### Pipeline (for each of the 19 configurations)

1. Build libxml2 with coverage instrumentation (gcov) in Docker.
2. Check with `xmllint --version` that every option really is on or off as requested.
3. Run the existing tests and measure coverage.
4. Run the generated tests on top and measure coverage again.

Coverage is measured on libxml2's own source files with gcovr: **line**, **branch** and **function**
coverage.

**How an array's coverage is counted:** a line counts as covered if **at least one** configuration
of the array executed it (the union). This is the fair comparison with the single default build. Each
configuration on its own has an option turned off, so it reaches less code than the default build
(see the collapsible in section 3).

## 3. Results: the four coverage settings

These are the four settings the advisor asked for:

| Setting | Tests | Configurations | Line | Branch | Function | Bugs exposed |
|---|---|---|--:|--:|--:|:-:|
| **1** | Existing | Default (1 config) | 65.7% | 54.5% | 92.0% | 0 |
| **2** | Existing + generated | Default (1 config) | **75.1%** | **62.7%** | **94.9%** | 6 |
| **3** | Existing | 2-way array (6 configs) | 65.8% | 54.5% | 91.9% | 2 |
| **3** | Existing | 3-way array (12 configs) | 65.8% | 54.5% | 91.9% | 3 |
| **4** | Existing + generated | 2-way array (6 configs) | **75.2%** | **62.8%** | **95.0%** | **11** |
| **4** | Existing + generated | 3-way array (12 configs) | **75.2%** | **62.8%** | **95.0%** | **11** |

The bugs are listed in [section 5](#5-bugs-found).

**Setting 1: existing tests on the default build.** This is the baseline. libxml2's own tests cover
65.7% of the lines (42,480 of 64,609), and every test passes.

**Setting 2: existing and generated tests on the default build.** The generated tests add **6,036
lines** (+9.4 points), 4,619 branches and 82 functions. They fail on 6 real bugs that the existing tests
miss.

**Setting 3: existing tests on the covering arrays.** Coverage barely moves. The 2-way array adds 58
lines and the 3-way array adds 63, because very little libxml2 code depends on the options. But **15
of the 18 array configurations have failing tests**, while the default build has none. They come from
3 bugs that appear only when an option is off. The 3-way array exposes one bug (bug 3) that the
2-way array misses.

**Setting 4: existing and generated tests on the covering arrays.** This is the highest coverage
(75.2%) and exposes **all 11 bugs**. It adds about 90 lines over setting 2: code that the default
build leaves out (compressed input and output, the THREADS-off code). With the generated tests, the
2-way array also exposes bug 3. Bugs 7 and 8 show up only in this setting.

<details>
<summary>Exact counts, and what each step adds</summary>

| Setting | Lines covered | Branches covered | Functions covered |
|---|--:|--:|--:|
| 1 | 42,480 / 64,609 | 30,421 / 55,854 | 2,530 / 2,751 |
| 2 | 48,516 / 64,609 | 35,040 / 55,854 | 2,612 / 2,751 |
| 3 (2-way) | 42,538 / 64,675 | 30,441 / 55,884 | 2,533 / 2,755 |
| 3 (3-way) | 42,543 / 64,675 | 30,446 / 55,884 | 2,533 / 2,755 |
| 4 (2-way) | 48,605 / 64,675 | 35,081 / 55,884 | 2,617 / 2,755 |
| 4 (3-way) | 48,607 / 64,675 | 35,084 / 55,884 | 2,617 / 2,755 |

The arrays have slightly larger totals because together they compile a little more code (for example
the ZLIB code that the default build leaves out).

| Step | Lines | Branches | Functions |
|---|--:|--:|--:|
| Add generated tests, default build (1 → 2) | +6,036 | +4,619 | +82 |
| 2-way array instead of default, existing tests (1 → 3) | +58 | +20 | +3 |
| 3-way array instead of default, existing tests (1 → 3) | +63 | +25 | +3 |
| 3-way instead of 2-way, existing tests | +5 | +5 | 0 |
| 3-way instead of 2-way, all tests | +2 | +3 | 0 |
| Everything vs. the baseline (1 → 4, 3-way) | +6,127 | +4,663 | +87 |

The 2-way vs. 3-way difference (+5 lines) is within the run-to-run variation of the tests (up to 5
lines).
</details>

<details>
<summary>Why one configuration alone has lower coverage than the default build</summary>

Every array configuration turns some options off. That removes those modules from the build, and
libxml2 also skips the tests that need them. So one configuration alone reaches less code than the
default build, where almost everything is on:

| Tests | Array | Line coverage of one configuration (min / mean / max) |
|---|---|---|
| Existing | 2-way | 58.3% / 61.7% / 64.8% |
| Existing | 3-way | 59.5% / 62.2% / 65.3% |
| Existing + generated | 2-way | 72.4% / 73.5% / 74.7% |
| Existing + generated | 3-way | 72.9% / 73.7% / 74.8% |

Per configuration: [results/coverage_table.md](results/coverage_table.md) (existing tests),
[results/generated/coverage_ab.md](results/generated/coverage_ab.md) (with the generated tests).
All coverage tables: [results/coverage_settings.md](results/coverage_settings.md).
</details>

## 4. How the AI-generated tests raised coverage

The AI (Claude) wrote the tests in four rounds, in a loop:

1. Pick a target: uncovered code in the gcovr report, or option combinations nobody tests.
2. Write a C test program. Every expected result cites the libxml2 documentation or the standard (XML,
   XPath, XML Schema, …).
3. Run it on all 19 configurations.
4. When a check fails, decide whether libxml2 is wrong (a bug) or the test is wrong. Wrong tests were
   corrected by hand, and each correction is recorded.
5. Measure the new coverage.

| Round | Target | Programs | Checks | Lines of test code | New libxml2 lines (default) | Line coverage (default) | Bugs found |
|---|---|--:|--:|--:|--:|--:|---|
| — | *existing tests only* | | | | | 65.7% | |
| 1 | Option pairs that libxml2's own tests never combine | 15 | 56 | 692 | +92 | 65.9% | 3 (now also in the 2-way array) |
| 2 | The largest uncovered code (writer, XPath, tree, reader, …) | 8 | 471 | 1,248 | +2,496 | 69.8% | 4, 5, 6 |
| 3 | Option triples, and behaviour when an option is off | 8 | 98 | 1,040 | +73 | 69.9% | 7, 8 |
| 4 | The remaining uncovered code, with a 75% target (schemas, parser, DOM, XPath, catalogs, …) | 9 | 512 | 2,310 | +3,375 | **75.1%** | 9, 10, 11 |
| **Total** | | **40** | **1,137** | **5,358** ⁴ | **+6,036** | **75.1%** | **8 new bugs** |

⁴ Includes the shared helper `gen_common.h` (68 lines).

- **Rounds 2 and 4 raised coverage.** They aimed directly at the largest uncovered code.
- **Rounds 1 and 3 found bugs but added little coverage.** Option-dependent code is small: only about
  66 lines are compiled only in non-default builds. But round 3 found bugs 7 and 8, which appear only
  when an option is off.
- **The AI makes mistakes.** Sometimes it wrote a wrong expected result (for example, it misread an
  XPath rule). Each such case was checked against the documentation and corrected by hand. Every
  correction is listed in [tests/generated/README.md](tests/generated/README.md).

## 5. Bugs found

| # | Bug | Found by | Setting | Configurations where it shows |
|---|---|---|:-:|---|
| 1 | XHTML output tests fail when HTML is off. The tests assume the HTML module but do not check for it. | existing tests | 3 | HTML off: 3 of 6 (2-way), 6 of 12 (3-way) |
| 2 | With XPATH off, XInclude with `xpointer()` silently includes nothing, with no error. | existing tests | 3 | XPATH off: 3 of 6, 6 of 12 |
| 3 | With VALID off, Relax NG validation accepts references to IDs that do not exist. | existing tests: **3-way only**; round 1: both arrays | 3, 4 | existing tests: 2 of 12 (3-way), 0 of 6 (2-way); generated tests: SCHEMAS on and VALID off, 1 of 6 and 3 of 12 |
| 4 | XPath `id('b3 b1')[1]` returns b3, but XPath requires document order (b1). | round 2 | 2, 4 | all with XPATH on (10 of 19) |
| 5 | A regular-expression function crashes (NULL pointer) on a counted transition. | round 2 | 2, 4 | all 19 |
| 6 | `xmlTextReaderIsDefault` always returns 0, although it is documented otherwise. | round 2 | 2, 4 | all 19 |
| 7 | With VALID off, asking the parser to validate reports every document as valid, with no error. | round 3 | **4 only** | VALID off: 3 of 6, 6 of 12 |
| 8 | With THREADS off, an error handler or setting installed before the first parse is silently reset. | round 3 | **4 only** | THREADS off: 3 of 6, 6 of 12 |
| 9 | `xmlDOMWrapRemoveNode` with a context loses the namespace of the removed node. | round 4 | 2, 4 | all 19 |
| 10 | `xmlXPathLeading` (EXSLT `set:leading`) uses the second node of the second set instead of the first, so it returns one node too many. | round 4 | 2, 4 | all with XPATH on (10 of 19) |
| 11 | XML Schema `xs:time` values that are the same instant in different time zones (13:00-02:00 and 15:00Z) compare as different. | round 4 | 2, 4 | all with SCHEMAS on (9 of 19) |

**By setting:** setting 1 finds 0 bugs, setting 2 finds 6 (4, 5, 6, 9, 10, 11), setting 3 finds 2
with the 2-way array and 3 with the 3-way array (1, 2, 3), and setting 4 finds all 11 with either
array. **Five bugs (1, 2, 3, 7, 8) can never show up on the default build**, because they need an
option to be off.

Source locations and how each bug was verified: [docs/findings.md](docs/findings.md).

## 6. Conclusions

1. **Generated tests are what raise coverage.** They raise line coverage from 65.7% to 75.1% on the
   default build (+6,036 lines). Changing configurations adds only about 60 to 90 lines.
2. **Covering arrays are what find option-related bugs.** Coverage barely changes, but 15 of 18 array
   configurations fail, and 5 of the 11 bugs exist only when an option is off. The default build
   cannot show them.
3. **The two together are best.** Setting 4 has the highest coverage and is the only setting that
   exposes all 11 bugs.
4. **3-way vs. 2-way:** the 3-way array costs twice as much (12 configurations, 340 s vs. 161 s to
   build and test) and covers the same code. With the existing tests it found one more bug (bug 3).
   With the generated tests, the 2-way array also catches that bug.
5. **Why not 100%?** About 16,100 lines are still not covered. At least 1,100 of them only handle
   out-of-memory errors, which a test can reach only by making `malloc` fail. Most of the rest are
   error messages for rare invalid inputs, deprecated functions and rarely used features
   (`xmlschemas.c` alone has 3,078 such lines). More coverage is possible, but each extra point needs
   many more tests.

## 7. How to reproduce

You need [Docker](https://www.docker.com/products/docker-desktop/) and git. Everything takes about 25
minutes on 4 cores.

```sh
git clone https://github.com/tunaerol/agentic-config-testing-libxml2.git
cd agentic-config-testing-libxml2
docker build -t ens491-libxml2 .
docker run --rm -it -v "$PWD:/work" -v "$PWD/../work:/home/tester/ens491-work" ens491-libxml2
# inside the container:
python3 scripts/run_config.py --default                               # setting 1
python3 scripts/run_config.py --csv configs/libxml2-2way.csv --all    # setting 3, 2-way
python3 scripts/run_config.py --csv configs/libxml2-3way.csv --all    # setting 3, 3-way
python3 scripts/run_generated.py --all                                # settings 2 and 4
python3 scripts/coverage_settings.py                                  # the four-settings table
```

More detail: [docs/method.md](docs/method.md) (pipeline), [docs/selection.md](docs/selection.md) (why
libxml2 and these options), [models/README.md](models/README.md) (covering arrays),
[results/README.md](results/README.md) (result files).

## Team

**Mert Can Kılıç** · **Tuna Erol** · **Mehmet Emre Tekeşin**
Advisor: **Prof. Cemal Yılmaz**
