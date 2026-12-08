# How the experiment works

This page explains the pipeline behind `scripts/run_config.py` and the known open issues.
It follows the SQLite study's method; the differences are listed at the end.

## What `run_config.py` does for one configuration

1. Reads one row of `configs/libxml2-2way.csv` or `configs/libxml2-3way.csv` (comment lines are
   skipped). `--default` uses configure's defaults instead (no option flags at all).
2. Turns each value into a `configure` flag using `models/libxml2-options.json`. Both directions are
   explicit (`--with-x` / `--without-x`), so no row depends on a default.
3. Builds libxml2 in a fresh directory with
   `CFLAGS="-O0 -g --coverage -fprofile-update=atomic"` and `--without-python`, then every program
   that `make check` runs, plus `testdso.la` for testModule.
4. Runs the freshly built `xmllint --version` and checks that each option's feature word
   (`XPath`, `HTML`, `Schemas`, `DTDValid`, `Zlib`, `Threads`) is present exactly when requested.
   The whole list is saved as `features.txt`, which also shows options that configure switched off
   silently (for example XPointer when XPath is off). On a mismatch the run stops and records it.
5. Deletes the coverage counters written by that check.
6. Copies `test/` and `result/` into the build directory (copies, not links: one test script writes a
   new expected-result file when one is missing) and runs libxml2's own test programs **one by one**, in
   the order of `check-local` in `Makefile.am`: runtest, testrecurse, testapi, testcatalog, testchar,
   testdict, testparser, testModule, runxmlconf, runsuite, the xmllint shell scripts, the two xmlcatalog
   scripts, and `make -C fuzz check`. Each program gets its own exit code and, where it prints one, its
   `Total N tests, M errors` count. A failing program does not stop the others.
7. Measures line, function and branch coverage of the library's own `.c` files (top level of the source
   tree) from the shared-library objects (`.libs/libxml2_la-*.gcda`). Test programs, xmllint and the fuzz
   harness are outside this boundary. The full gcovr report is kept in the work folder for the array
   comparison and the generated tests.
8. Writes `results/runs/<config>/summary.json` with **separate** statuses for build, option check,
   tests and coverage, plus `build.log`, `tests.log`, `features.txt` and `coverage/summary.json`.

## Generated tests (`run_generated.py`)

After `run_config.py`, each `tests/generated/gen_*.c` is compiled against that configuration's build
(its `include/` and `.libs/libxml2.so`) and run once in an empty folder. The counters then hold the
native suite **plus** the generated tests; the difference to the saved "before" report is what the
generated tests add. Each file ends with a machine-readable `RESULT ... checks= failures= skipped=` line.

## Known open issues

- **W3C suites not included.** `runxmlconf` needs the W3C XML conformance suite in `xmlconf/` and
  `runsuite` can use the W3C XML Schema suite in `xstc/`. Both are downloaded from w3.org by libxml2's
  maintainers and are not in the git tree; w3.org could not be reached from the build environment, so
  runxmlconf runs 0 tests and runsuite runs only the suites that ship with the source. Adding them would
  raise the coverage numbers for every row; it does not change the comparison between rows.
- **Expected errors in runsuite.** "XML Schemas datatypes test suite from James Clark" always reports
  3 errors and "3 errors were expected"; libxml2 does not count them as failures, and neither do we.
- **Network.** Tests that refer to `http://example.org/...` or `http://example.invalid/...` print
  "failed to load" warnings in every configuration; libxml2 2.15 has no network I/O, and these are part of
  the expected results.
- **Architecture.** The image is built for the host's architecture. Results from different architectures
  should not be mixed in one comparison. The results here come from Linux x86_64, 4 cores.

## Differences from the SQLite study

| | SQLite study | This study |
|---|---|---|
| Options | 4 compile-time macros (`-D...`) | 6 `configure` switches |
| Proof that options took effect | `PRAGMA compile_options` | `xmllint --version` feature list |
| Native tests | `test/quick.test` (Tcl), 25–40 min | the `make check` programs (C), about 30 s |
| Covering arrays | 2-way (ACTS) | 2-way and 3-way (own generator + verifier, ACTS model included) |
| Coverage boundary | `sqlite3.c` | libxml2's top-level `.c` files |
| Generated tests | Tcl, SQLite's `tester.tcl` | C, libxml2 public API, `#ifdef` guards like libxml2's own tests |

## Run-to-run variation

The whole pipeline was run twice (before each round of generated tests). Build, option check and every
test result were identical; line coverage differed by at most 5 lines per configuration, probably from
thread timing in the threaded tests (not verified). The tables use the second run. `run_generated.py`
must follow a fresh `run_config.py` run, because it adds to the same coverage counters.
