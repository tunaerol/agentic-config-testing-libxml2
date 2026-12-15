<div align="center">

# Agentic Config Testing · libxml2

**Can an AI agent find the configuration-option interactions that a program's own tests miss?**

ENS 491/492 Graduation Project · Sabancı University · Project #516

[Setup](#1-setup) ·
[Coverage results](#2-coverage-results) ·
[2-way vs. 3-way](#3-2-way-vs-3-way) ·
[What we found](#4-what-we-found) ·
[AI-generated tests](#5-ai-generated-tests) ·
[Run it yourself](#run-it-yourself)

</div>

---

## 1. Setup

**System:** libxml2 2.15.4, the XML library behind xmllint, libxslt, PHP and Python's lxml.

**Six configuration options**, each on or off:

| Option | What it adds | Default |
|---|---|---|
| `XPATH` | XPath queries | on |
| `HTML` | HTML parser and serializer | on |
| `SCHEMAS` | XML Schema and Relax NG validation | on |
| `VALID` | DTD validation | on |
| `ZLIB` | reading gzip-compressed input | off |
| `THREADS` | thread support | on |

**Configurations tested:**

- **Default:** the build you get with no options, 1 configuration.
- **2-way covering array:** every on/off combination of every *pair* of options, 6 configurations ([csv](configs/libxml2-2way.csv)).
- **3-way covering array:** every on/off combination of every *triple* of options, 12 configurations ([csv](configs/libxml2-3way.csv)).

Testing all combinations would take 64 configurations.

**Test suites:**

- **Existing tests:** libxml2's own test suite (`make check`).
- **Generated tests:** 40 extra C test programs written by the AI in four rounds ([tests/generated](tests/generated/)).

For every configuration we build libxml2 with coverage instrumentation in Docker, check that each option is
really on or off, run the tests, and measure line, branch and function coverage with gcov/gcovr.

## 2. Coverage results

### How many tests

| Test suite | Programs | Test cases / checks | Lines of test code | libxml2 lines covered (default build) |
|---|--:|--:|--:|--:|
| Existing libxml2 tests (`make check`) | 14 | 5,430 test cases ¹ | 14,230 ² | 42,480 (65.7%) |
| Generated, round 1: option pairs | 15 | 56 checks | 692 | +92 |
| Generated, round 2: largest uncovered code | 8 | 471 checks | 1,248 | +2,496 |
| Generated, round 3: option triples and options turned off | 8 | 98 checks | 1,040 | +73 |
| Generated, round 4: remaining uncovered code, aiming for 75% | 9 | 512 checks | 2,310 | +3,375 |
| **Generated, total** | **40** | **1,137 checks** | **5,358** ³ | **+6,036 → 48,516 (75.1%)** |

¹ Counted by `runtest` (3,910), `runsuite` (1,471) and `testrecurse` (49) on the default build. The
other programs (for example `testapi`, which calls every public function) report only pass/fail, so
their test cases are not counted. A generated "check" is one assertion with an expected result. Some
checks need an option, so a single configuration runs fewer of them (1,117 on the default build).
² C source of the 10 test programs; libxml2's test input and expected-output files are not counted.
³ Includes the shared helper `gen_common.h` (68 lines).

"Lines covered" are lines of libxml2 source code executed by the tests, so about 5,400 lines of generated
test code made 6,036 more lines of the library run.

### Coverage in the four settings

The four settings requested:

| # | Tests | Configurations | Line | Branch | Function |
|---|---|---|--:|--:|--:|
| 1 | Existing | Default | 65.7% | 54.5% | 92.0% |
| 2 | Existing + generated | Default | **75.1%** | **62.7%** | **94.9%** |
| 3 | Existing | 2-way array (6 configs) | 65.8% | 54.5% | 91.9% |
| 3 | Existing | 3-way array (12 configs) | 65.8% | 54.5% | 91.9% |
| 4 | Existing + generated | 2-way array (6 configs) | **75.2%** | **62.8%** | **95.0%** |
| 4 | Existing + generated | 3-way array (12 configs) | **75.2%** | **62.8%** | **95.0%** |

For an array, the coverage is the **total over all its configurations**: a line counts as covered if
at least one configuration executed it.

**What this shows:**

1. **The generated tests raise coverage in every setting**, by about 9.4 points of lines (+6,000 lines)
   and 8 points of branches (+4,600 branches).
2. **Running on many configurations barely adds coverage** compared with the default build: about
   60 more lines with the existing tests and about 90 with all tests. Those lines are code that the
   default build leaves out (compressed input and output from ZLIB, and the code used when THREADS is off).
3. **The 3-way array covers the same code as the 2-way array.** The difference is 5 lines, which is
   within the run-to-run variation of the tests.

<details>
<summary><b>Why a single configuration has lower coverage than the default build</b></summary>

Every configuration except the default turns some options off. Turning an option off removes that
module from the build, and libxml2 also skips the tests that need it. So one configuration on its own
reaches less code than the default build, where almost everything is on:

| Tests | Array | Line coverage of one configuration (min / mean / max) |
|---|---|---|
| Existing | 2-way | 58.3% / 61.7% / 64.8% |
| Existing | 3-way | 59.5% / 62.2% / 65.3% |
| Existing + generated | 2-way | 72.4% / 73.5% / 74.7% |
| Existing + generated | 3-way | 72.9% / 73.7% / 74.8% |

That is why the table above reports the total over the array, which is the fair comparison with the
default build. Per-configuration numbers: [results/coverage_table.md](results/coverage_table.md);
all coverage tables: [results/coverage_settings.md](results/coverage_settings.md).
</details>

## 3. 2-way vs. 3-way

| | 2-way | 3-way |
|---|--:|--:|
| Configurations | 6 | 12 |
| Build + test time | 161 s | 340 s |
| Line coverage, existing tests | 65.8% | 65.8% |
| Line coverage, existing + generated | 75.2% | 75.2% |
| Failure classes exposed by libxml2's own tests | 2 | **3** |

The 3-way array costs twice as much and adds no coverage, but it **exposes one bug that the 2-way
array misses** (finding 3 below). libxml2's own tests only show this bug when three options are set
together (XPATH on, SCHEMAS on, VALID off), and no 2-way configuration has that combination.

## 4. What we found

The default build passes all its tests. **15 of the 18** covering-array configurations do not.

| # | Finding | Found by |
|---|---|---|
| 1 | XHTML output tests fail when HTML is off: the tests assume the HTML module but are not guarded. | both arrays |
| 2 | With XPATH off, XInclude with `xpointer()` silently includes nothing, with no error. | both arrays |
| 3 | With VALID off, Relax NG validation accepts references to IDs that do not exist. | **3-way array only** |
| 4 | XPath `id('b3 b1')[1]` returns b3, but the XPath standard requires b1 (document order). | generated tests |
| 5 | A regular-expression function crashes (NULL pointer) on a counted transition. | generated tests |
| 6 | `xmlTextReaderIsDefault` always returns 0 although it is documented otherwise. | generated tests |
| 7 | With VALID off, asking the parser to validate reports every document as valid, with no error. | generated tests, both arrays |
| 8 | With THREADS off, an error handler or setting installed before the first parse is silently reset. | generated tests, both arrays |
| 9 | `xmlDOMWrapRemoveNode` with a context loses the namespace of the removed node. | generated tests |
| 10 | `xmlXPathLeading` (EXSLT `set:leading`) uses the second node of the second set instead of the first, so it returns one node too many. | generated tests |
| 11 | XML Schema `xs:time` values that are equal across time zones (13:00-02:00 and 15:00Z) compare as different. | generated tests |

Details, source locations and how each was verified: [docs/findings.md](docs/findings.md).

## 5. AI-generated tests

The AI wrote the tests in four rounds. Every test was run on all 19 configurations.

| Round | Aim | Files | Line coverage, default build |
|---|---|--:|---|
| 1 | Option pairs that libxml2's own tests never check together | 15 | 65.7% → 65.9% |
| 2 | The largest uncovered parts of the code (writer, XPath, tree, reader, …) | 8 | 65.9% → 69.8% |
| 3 | Option triples, and what happens when an option is off | 8 | 69.8% → 69.9% |
| 4 | The remaining uncovered code, with a 75% target (schemas, parser, DOM, XPath, catalogs, …) | 9 | 69.9% → **75.1%** |

- **Round 1** found bug 3 in configurations where libxml2's own tests stay silent.
- **Round 2** gave most of the coverage gain and found bugs 4–6.
- **Round 3** adds little coverage (+73 lines on the default build, +92 over the arrays), because
  very little libxml2 code depends on the options. But it found **bugs 7 and 8**, which only show up
  when an option is off. Each of them fails in exactly the 9 configurations with that option off.
- **Round 4** went back to the largest uncovered code and reached the 75% target (+3,375 lines). It
  found **bugs 9–11**.
- **Is there a limit?** Not a hard one, but each extra point costs more tests. Of the 16,093 lines still
  not run, at least 1,100 only report out-of-memory errors (reachable only by making `malloc` fail), and
  most of the rest are error messages for rare invalid inputs, deprecated functions and rarely used
  features. `xmlschemas.c` alone has 3,078 of them.
- The AI sometimes wrote a wrong expected result. We corrected these by hand and recorded each correction in
  [tests/generated/README.md](tests/generated/README.md).

---

## Run it yourself

Requirements: [Docker](https://www.docker.com/products/docker-desktop/) and git.

```sh
git clone https://github.com/tunaerol/agentic-config-testing-libxml2.git
cd agentic-config-testing-libxml2
docker build -t ens491-libxml2 .
docker run --rm -it -v "$PWD:/work" -v "$PWD/../work:/home/tester/ens491-work" ens491-libxml2
# inside the container:
python3 scripts/run_config.py --default                               # one configuration, about 1 minute
python3 scripts/run_config.py --csv configs/libxml2-3way.csv --all    # a whole array
python3 scripts/run_generated.py --all                                # add the generated tests
python3 scripts/coverage_settings.py                                  # the four-settings table
```

Running everything takes about 25 minutes on 4 cores. More detail:
[docs/method.md](docs/method.md) (method), [docs/selection.md](docs/selection.md) (why libxml2 and these
options), [models/README.md](models/README.md) (how the covering arrays were made),
[results/README.md](results/README.md) (what each result file holds).

## Team

**Mert Can Kılıç** · **Tuna Erol** · **Mehmet Emre Tekeşin**
Advisor: **Prof. Cemal Yılmaz**
