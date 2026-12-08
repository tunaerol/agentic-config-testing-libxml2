# LLM-generated tests for untested option pairs

Created 8 December 2026, following the first agentic iteration of the SQLite study: an LLM selects
option pairs that libxml2's own tests do not guard on, writes tests for them, runs them on every
configuration of both covering arrays, and the effect is measured as before/after coverage.

**Who wrote the tests:** Claude (model `claude-opus-5-5`) in a Claude Code session requested by Tuna.
The session had this repository, the libxml2 2.15.4 source and the 19 coverage builds. It was not an
autonomous agent program yet; the loop (select gap → write → run → revise) was carried out step by step
in the session. Every revision is listed below.

## 1. Gap selection

Input: [tests/existing/feature-map.md](../existing/feature-map.md). 14 of the 15 option pairs are never
guarded together in any test source. One file per pair:

| Pair | File | What it tests |
|---|---|---|
| XPATH × HTML | `gen_xpath_html.c` | XPath on HTML-parser documents: lower-cased names, implied end tags, `id()` |
| XPATH × SCHEMAS | `gen_xpath_schemas.c` | `xs:unique` identity constraints; `xs:ID` registered by validation, found by XPath `id()` |
| XPATH × ZLIB | `gen_xpath_zlib.c` | XPath over a gzip file read with and without `XML_PARSE_UNZIP` |
| XPATH × THREADS | `gen_xpath_threads.c` | one compiled XPath expression, 8 threads × 200 evaluations |
| HTML × SCHEMAS | `gen_html_schemas.c` | XSD validation of an HTML document node with implied `<html>/<body>` |
| HTML × VALID | `gen_html_valid.c` | `xmlValidateDtd()` on an HTML document; duplicate HTML ids |
| HTML × ZLIB | `gen_html_zlib.c` | gzip-compressed HTML input |
| HTML × THREADS | `gen_html_threads.c` | 8 threads × 100 HTML parses + serializations, identical output |
| SCHEMAS × VALID | `gen_schemas_valid.c` | DTD default attributes (`XML_PARSE_DTDATTR`) seen by an XSD |
| SCHEMAS × ZLIB | `gen_schemas_zlib.c` | gzip schema and instance files |
| SCHEMAS × THREADS | `gen_schemas_threads.c` | one compiled schema, a validation context per thread |
| VALID × ZLIB | `gen_valid_zlib.c` | DTD validation of gzip documents; a gzip external DTD |
| VALID × THREADS | `gen_valid_threads.c` | parallel DTD validation, per-context validity and error counts |
| ZLIB × THREADS | `gen_zlib_threads.c` | parallel reads of gzip files |

Plus `gen_relaxng_valid.c` for Relax NG (built with SCHEMAS) × VALID, the pair behind finding 5.3 of the
[README](../../README.md#53-relax-ng-accepts-dangling-idrefs-when-valid-is-off--found-only-by-the-3-way-array).

## 2. Test design

- Plain C against libxml2's public API, shared helpers in `gen_common.h`. Every file compiles in every
  configuration: parts that need an option are guarded with the same `LIBXML_*_ENABLED` macros libxml2's
  own tests use, and are reported as skipped when compiled out.
- Oracle: libxml2's documentation (doc comments in `include/libxml/*.h`) or a standard (XSD, XML 1.0).
  Where no document fixes the value, the check is marked **CHARACTERIZATION** (observed behaviour).
- Fixture files are written by the test itself into an empty folder (gzip files with zlib directly, not
  with libxml2, so the writer is not the code under test).

## 3. Validation (each file × each of the 19 configurations)

| Round | Problem | Kind | Action |
|---|---|---|---|
| 1 | `xpath_html-1.5` expected `id('second')` to contain `Twoc`; got `Two` | **wrong expectation** (LLM error): in HTML, `<table>` closes an open `<p>` | expectation fixed, reason in comment, check 1.7 added for the auto-close |
| 1 | `schemas_valid-1.3` expected `XML_PARSE_DTDVALID` alone to add DTD default attributes | **wrong expectation** (LLM error): `SAX2.c` adds defaults only with `XML_PARSE_DTDATTR` | expectation reversed, 1.6 added for `DTDVALID \| DTDATTR` |
| 1 | `gen_relaxng_valid`: the schema did not compile | **invalid test** (LLM error): it used the RELAX NG DTD-compatibility datatype library, which libxml2 does not implement (`relaxng.c:11`, TODO list) | switched to XML Schema datatypes, as libxml2's own testsuite.xml does |
| 1 | `gen_schemas_threads` flooded stderr with expected validation errors | harness problem: libxml2's error handlers are per thread | `gen_quiet()` is now called in every worker thread |
| 1 | `relaxng_valid-1.2` fails on 2w-02, 3w-01, 3w-09, 3w-10 | **finding** 5.3 | kept failing on purpose |
| 2 | only `relaxng_valid-1.2` fails, on exactly the 4 configurations with SCHEMAS on and VALID off | expected | – |

Round-2 result per file and configuration: [results/generated/coverage_ab.md](../../results/generated/coverage_ab.md).

## 4. Coverage before / after

+0 to +105 lines per configuration, at most 0.23 percentage points. Examples of what the native suite
never runs and the generated tests do (default build):

| File | Functions reached for the first time or on new lines |
|---|---|
| `valid.c` | `xmlValidateDtd` (21 lines), `xmlValidateOneElement` (4) — DTD validation of an HTML document |
| `xpath.c` | `xmlXPathCompareNodeSetFloat` (19), `xmlXPathSumFunction` (9), `xmlXPathCompareNodeSetValue` (6) |
| `parser.c` | `xmlSAXParseDTD` (13) — loading an external DTD with `xmlParseDTD` |
| `xmlschemas.c` | `xmlSchemaFormatNodeForError`, `xmlSchemaEvalErrorNodeType` — schema errors on HTML nodes |

The gain is larger than in the SQLite study (0 to 7 lines) because libxml2's suite leaves more uncovered,
but still small: most uncovered code is error handling and rarely used API, not option-pair code.

## 5. Running

```sh
python3 scripts/run_generated.py --all                       # after run_config.py, inside the container
python3 scripts/make_generated_table.py > results/generated/coverage_ab.md
```

One file by hand (paths of one build):
```sh
b=~/ens491-work/builds/default
gcc -I $b/include -I /opt/libxml2-2.15.4/include -I tests/generated tests/generated/gen_xpath_html.c \
    -L $b/.libs -lxml2 -lpthread --coverage -o /tmp/t && LD_LIBRARY_PATH=$b/.libs /tmp/t
```
