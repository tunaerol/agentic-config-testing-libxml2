<div align="center">

# Agentic Config Testing · libxml2

**Can an AI agent find the configuration-option interactions that a program's own tests miss?**

ENS 491/492 Graduation Project · Sabancı University · Project #516

![System](https://img.shields.io/badge/system-libxml2%202.15.4-4c7a2f)
![Covering arrays](https://img.shields.io/badge/covering%20arrays-2--way%20%2B%203--way-6f42c1)
![Environment](https://img.shields.io/badge/environment-Docker-2496ED)

[What we did](#1-what-we-did) ·
[How](#2-how-we-did-it) ·
[Results](#3-results) ·
[2-way vs. 3-way](#4-2-way-vs-3-way) ·
[Findings](#5-findings) ·
[AI-generated tests](#6-ai-generated-tests) ·
[Run it yourself](#run-it-yourself)

</div>

---

This repository repeats the study of
[mertkilic07/agentic-config-testing](https://github.com/mertkilic07/agentic-config-testing)
(SQLite 3.46.1) on a second system, **libxml2**, and adds a second, stronger covering array.
Same pipeline, same tools where possible (Docker, gcov/gcovr 8.3, the program's own test suite,
LLM-written tests for untested option pairs).

## 1. What we did

We study **libxml2 2.15.4** (the XML library behind xmllint, libxslt, PHP, Python's lxml, and more)
and six of its `configure` options:

| Option | What it adds | Default |
|---|---|---|
| `XPATH` | XPath 1.0 queries (and, through configure, XPointer, C14N, Schematron) | on |
| `HTML` | the HTML parser and serializer | on |
| `SCHEMAS` | W3C XML Schema validation (and, through configure, Relax NG) | on |
| `VALID` | DTD validation | on |
| `ZLIB` | reading gzip-compressed input | off |
| `THREADS` | thread support | on |

Why libxml2: its own test suite runs in about 30 seconds per configuration (SQLite's took 25–40 minutes)
and it leaves much more code uncovered (**65.7%** line coverage on the default build vs. about 96% for
SQLite), so there is room for generated tests to add coverage. Why these six options and not others:
[docs/selection.md](docs/selection.md).

## 2. How we did it

```
 configuration model ──► covering arrays ──► 6 + 12 configurations ──► for each one:
 (6 options, on/off)     2-way and 3-way      (instead of 64)            build libxml2 with coverage
                                                                        check options really on (xmllint --version)
                                                                        run libxml2's OWN tests (make check programs)
                                                                        measure code coverage (gcovr)
                                                                               │
                                                                               ▼
                         results tables ──► gap analysis ──► AI writes tests ──► before/after coverage
```

- **Two covering arrays.** The **2-way** array (6 rows) contains every on/off combination of every
  *pair* of options; the **3-way** array (12 rows) contains every combination of every *triple*.
  Both are the smallest possible for six on/off options. All 64 combinations would be exhaustive.
  → [configs/libxml2-2way.csv](configs/libxml2-2way.csv), [configs/libxml2-3way.csv](configs/libxml2-3way.csv)
- **Tool.** NIST ACTS could not be downloaded in the build environment, so the arrays come from
  [scripts/covering_array.py](scripts/covering_array.py) and are verified by an independent check that
  enumerates every pair and triple. The ACTS model is included to regenerate them with ACTS.
  → [models/README.md](models/README.md)
- **One command per configuration.** `scripts/run_config.py` builds, checks, tests and measures, with a
  separate status for each stage. → [docs/method.md](docs/method.md)
- **Same machine, same conditions** for all runs (Docker, Ubuntu 24.04, Linux x86_64, non-root user).

## 3. Results

libxml2's own tests on the default build and on all 18 covering-array configurations (✓ = option on).
Full table with per-program results: [results/coverage_table.md](results/coverage_table.md)

| Config | XPATH | HTML | SCHEMAS | VALID | ZLIB | THREADS | Counted tests | Errors | Failing programs | Line cov. | Branch cov. |
|---|:-:|:-:|:-:|:-:|:-:|:-:|--:|--:|---|--:|--:|
| default | ✓ | ✓ | ✓ | ✓ | | ✓ | 5,430 | 0 | – | 65.7% | 54.5% |
| 2w-01 | ✓ | | ✓ | ✓ | ✓ | ✓ | 5,183 | 11 | runtest | 64.8% | 53.5% |
| 2w-02 | | ✓ | ✓ | | | | 2,700 | 30 | runtest, scripts | 63.1% | 51.9% |
| 2w-03 | ✓ | ✓ | | | | ✓ | 3,081 | 0 | – | 61.7% | 49.7% |
| 2w-04 | ✓ | ✓ | | ✓ | ✓ | | 2,913 | 0 | – | 62.6% | 50.6% |
| 2w-05 | | | | | ✓ | ✓ | 2,407 | 40 | runtest, scripts | 58.3% | 46.4% |
| 2w-06 | | | | ✓ | | | 2,233 | 41 | runtest, scripts | 59.4% | 47.7% |
| 3w-01 | ✓ | ✓ | ✓ | | ✓ | | 4,598 | 4 | **runsuite** | 65.2% | 54.0% |
| 3w-02 | | ✓ | ✓ | ✓ | | ✓ | 3,526 | 30 | runtest, scripts | 63.7% | 52.5% |
| 3w-03 | | | | ✓ | ✓ | | 2,233 | 41 | runtest, scripts | 59.5% | 47.7% |
| 3w-04 | ✓ | | | | | ✓ | 2,834 | 10 | runtest | 60.0% | 47.9% |
| 3w-05 | | ✓ | | | | | 2,154 | 30 | runtest, scripts | 60.3% | 48.7% |
| 3w-06 | ✓ | ✓ | | ✓ | ✓ | ✓ | 3,413 | 0 | – | 62.7% | 50.7% |
| 3w-07 | ✓ | | ✓ | ✓ | | | 4,683 | 11 | runtest | 64.8% | 53.5% |
| 3w-08 | | | | ✓ | | ✓ | 2,733 | 41 | runtest, scripts | 59.5% | 47.8% |
| 3w-09 | | | ✓ | | ✓ | ✓ | 2,953 | 40 | runtest, scripts | 61.9% | 50.7% |
| 3w-10 | ✓ | ✓ | ✓ | | | ✓ | 5,098 | 4 | **runsuite** | 65.2% | 54.0% |
| 3w-11 | | ✓ | ✓ | ✓ | ✓ | | 3,026 | 30 | runtest, scripts | 63.7% | 52.5% |
| 3w-12 | ✓ | | | | ✓ | | 2,334 | 10 | runtest | 60.0% | 47.8% |

- Every build succeeded and every option was confirmed on or off as requested (19 of 19).
- The default build passes everything. **15 of the 18** covering-array configurations do not.
- *Counted tests* drops from 5,430 to about 2,200 when options are off: libxml2 compiles option-dependent
  tests out with `#ifdef`, so they silently disappear rather than being reported as skipped.
- Every failure belongs to one of three classes, explained in [Findings](#5-findings).
- Baseline coverage is **65.7% of lines, 54.5% of branches, 92.0% of functions** (function coverage is high
  because `testapi` calls every public function once with trivial arguments).

## 4. 2-way vs. 3-way

The question behind the additional covering array: does testing every *triple* find anything that testing
every *pair* misses? → [results/array_comparison.md](results/array_comparison.md)

| | 2-way | 3-way |
|---|--:|--:|
| Configurations | 6 | 12 |
| Build + test time, sum | 161 s | 338 s |
| Pairs covered | 60/60 | 60/60 |
| Triples covered | 112/160 | 160/160 |
| Union line coverage (lines covered in at least one row) | 65.8% | 65.8% (+5 lines) |
| F1 XHTML tests fail (HTML off) | exposed | exposed |
| F2 XInclude / shell tests fail (XPATH off) | exposed | exposed |
| **F3 Relax NG ignores dangling IDREFs (VALID off)** | **not exposed** | **exposed (3w-01, 3w-10)** |

The 3-way array costs twice as much and adds almost no coverage, but it exposes one failure class that
the 2-way array cannot: libxml2's own suite only *shows* F3 when **XPATH on, SCHEMAS on and VALID off**
hold at the same time (finding 5.3), and no row of the 2-way array has that triple.

## 5. Findings

### 5.1 XHTML serialization tests assume the HTML module &nbsp;·&nbsp; *found by both covering arrays*

`runtest` fails on `test/xhtml1`, `test/xhtmlcomp` (and `test/valid/xhtml1.xhtml` when VALID is on)
in every configuration with HTML off. The XHTML compatibility rules of the serializer
(`xhtmlNodeDumpOutput`, `xmlsave.c:1302`) are compiled only with `LIBXML_HTML_ENABLED`. Without them a
document with an XHTML doctype is written as plain XML: the `xmlns="http://www.w3.org/1999/xhtml"`
declaration and the `<meta http-equiv>` element are not added, `<p></p>` becomes `<p/>` and
`<img ... />` becomes `<img .../>`. The expected outputs in `result/` assume the HTML module and the
tests are not guarded. This is a test-suite guard gap, like the SQLite FTS5/FTS3 one (SQLite finding 4.1).

### 5.2 Without XPATH, XInclude with `xpointer()` silently includes nothing &nbsp;·&nbsp; *found by both covering arrays*

With `--without-xpath`, configure also turns XPointer off (`configure.ac`, "Disable dependent modules"),
but XInclude stays on. An include such as `href="something.xml#xpointer(//p)"` is then **replaced by
nothing, with no error and exit code 0** (`xmllint --xinclude test/XInclude/docs/nodes.xml`). In
`xinclude.c:1207` the whole XPointer branch is inside `#ifdef LIBXML_XPTR_ENABLED`, and there is no
`#else` that reports the unsupported fragment. libxml2's tests catch it only as a wrong output
(`runtest` XInclude groups, 30 errors in every XPATH-off row); the xmllint shell scripts fail for the
same reason (`cd //e` needs XPath). Whether libxml2's developers regard the silent drop as a defect: *not verified*.

### 5.3 Relax NG accepts dangling IDREFs when VALID is off &nbsp;·&nbsp; *found only by the 3-way array*

`runsuite` reports 4 errors in the "Relax NG test suite for libxml2": invalid instances with an IDREF that
matches no ID (`test/relaxng/testsuite.xml`, "Test of ID/IDREF") are accepted. Cause: the final ID/IDREF
check of Relax NG validation calls `xmlValidateDocumentFinal()` and is wrapped in
`#ifdef LIBXML_VALID_ENABLED` (`relaxng.c:10496`). Relax NG itself is built whenever SCHEMAS is on.

Why only the 3-way array sees it: the defect needs SCHEMAS on and VALID off (a **pair**), but the test
that detects it lives in `runsuite`, which is compiled only when XPATH is also on
(`runsuite.c:21`; otherwise it prints "runsuite requires support for schemas and xpath" and exits 0).
So libxml2's own suite *reports* it only for the **triple** XPATH on, SCHEMAS on, VALID off. 2w-02 has
the defect (SCHEMAS on, VALID off) but XPATH off, so its suite stays silent; the AI-generated test
`gen_relaxng_valid.c` (no XPath needed) fails there and in 3w-09 too. Verified: compiled out in source,
reproduced by the generated test in all four SCHEMAS-on/VALID-off configurations, passes in all others.

### 5.4 Smaller observations

- **runsuite and runxmlconf can "pass" with 0 tests.** runsuite when XPATH or SCHEMAS is off;
  runxmlconf always here, because the W3C conformance suite is not in the libxml2 repository.
- **Compressed input and schemas (characterization).** `xmlSchemaValidateFile()` ignores its `options`
  argument ("currently unused"), so since 2.14 (decompression is opt-in with `XML_PARSE_UNZIP`) it cannot
  validate a `.gz` instance, and `xmlSchemaNewParserCtxt()` cannot read a `.gz` schema. The HTML parser has no
  `UNZIP` option at all. Recorded by `gen_schemas_zlib.c` and `gen_html_zlib.c`; whether this is intended:
  *not verified*.

## 6. AI-generated tests

| Step | Result |
|---|---|
| **Find the gaps** | We mapped libxml2's test sources to the option macros that guard them ([feature map](tests/existing/feature-map.md)). **14 of the 15** option pairs are never guarded together (only XPATH × VALID is). A proxy, as in the SQLite study. |
| **Write tests** | An LLM wrote 15 C test files against the libxml2 API: one per unguarded pair, plus `gen_relaxng_valid.c` for finding 5.3. → [tests/generated](tests/generated/) |
| **Validate** | Every file was run on all 19 configurations. In round 1, 3 expectations were wrong (the LLM's mistakes) and were corrected with the reason in a comment; this is recorded, not hidden. |
| **Find** | `gen_relaxng_valid` fails in all 4 configurations with SCHEMAS on and VALID off, including two where libxml2's own suite is silent (finding 5.3). |
| **Measure** | +0 to +105 lines per configuration (at most 0.23 percentage points). New lines are mostly option-pair code that the native suite never runs, e.g. `xmlValidateDtd()` (DTD validation of an HTML document), XPath number comparisons, `xmlSAXParseDTD()`, and Schema error formatting for HTML nodes. → [before/after](results/generated/coverage_ab.md) |

As in the SQLite study, the AI worked step by step in a session; it is not yet an autonomous agent.

---

## Run it yourself

Requirements: [Docker](https://www.docker.com/products/docker-desktop/) and git.

```sh
git clone https://github.com/tunaerol/agentic-config-testing-libxml2.git
cd agentic-config-testing-libxml2
docker build -t ens491-libxml2 .
docker run --rm -it -v "$PWD:/work" ens491-libxml2       # Windows PowerShell: -v "${PWD}:/work"
python3 scripts/run_config.py --default                  # inside the container: about 1 minute
```

| Goal | Command |
|---|---|
| Generate / verify the covering arrays | `python3 scripts/covering_array.py --strength 3 --out configs/libxml2-3way.csv` / `--verify configs/libxml2-3way.csv --strength 3` |
| Run one configuration | `python3 scripts/run_config.py --csv configs/libxml2-3way.csv --row 1` |
| Run a whole array / the default build | `--all` / `--default` instead of `--row N` |
| Results table | `python3 scripts/make_table.py > results/coverage_table.md` |
| Compare the two arrays | `python3 scripts/compare_arrays.py > results/array_comparison.md` |
| Map existing tests to options | `python3 scripts/map_features.py --json tests/existing/feature-map.json --md tests/existing/feature-map.md` |
| Run the generated tests, before/after coverage | `python3 scripts/run_generated.py --all`, then `python3 scripts/make_generated_table.py > results/generated/coverage_ab.md` |

All 19 configurations take about 10 minutes on 4 cores. To keep the full coverage reports between
container runs, also mount a work folder: `-v "$PWD/../work:/home/tester/ens491-work"`.

<details>
<summary><b>Repository structure</b></summary>

```
.
├── Dockerfile            # pinned environment: libxml2 2.15.4 source, gcc, zlib, gcovr 8.3
├── configs/              # 2-way and 3-way covering arrays
├── docs/                 # method, system/option selection
├── models/               # configuration model, ACTS input
├── results/
│   ├── runs/             # one folder per configuration: summary.json, logs, features, coverage summary
│   ├── generated/        # generated-test results and before/after coverage
│   ├── coverage_table.md
│   └── array_comparison.md
├── scripts/              # arrays, runner, tables, feature map, generated-test runner
└── tests/
    ├── existing/         # which existing libxml2 tests depend on which option
    └── generated/        # AI-generated tests for untested option pairs
```
</details>

## Team

**Mert Can Kılıç** · **Tuna Erol** · **Mehmet Emre Tekeşin**
Advisor: **Prof. Cemal Yılmaz**
