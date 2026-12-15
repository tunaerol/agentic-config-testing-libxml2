# LLM-generated tests (four rounds)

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

Plus `gen_relaxng_valid.c` for Relax NG (built with SCHEMAS) × VALID, the pair behind finding 3 in
[docs/findings.md](../../docs/findings.md).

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
| 1 | `relaxng_valid-1.2` fails on 2w-02, 3w-01, 3w-09, 3w-10 | **finding** 3 | kept failing on purpose |
| 2 | only `relaxng_valid-1.2` fails, on exactly the 4 configurations with SCHEMAS on and VALID off | expected | – |

Round-2 result per file and configuration: [results/generated/coverage_ab.md](../../results/generated/coverage_ab.md).

## 4. Coverage before / after (round 1 alone)

Measured when only the 15 round-1 files existed: +0 to +105 lines per configuration, at most 0.23
percentage points. (The tables in `results/generated/` now show both rounds together; see section 5.) Examples of what the native suite
never runs and the generated tests do (default build):

| File | Functions reached for the first time or on new lines |
|---|---|
| `valid.c` | `xmlValidateDtd` (21 lines), `xmlValidateOneElement` (4) — DTD validation of an HTML document |
| `xpath.c` | `xmlXPathCompareNodeSetFloat` (19), `xmlXPathSumFunction` (9), `xmlXPathCompareNodeSetValue` (6) |
| `parser.c` | `xmlSAXParseDTD` (13) — loading an external DTD with `xmlParseDTD` |
| `xmlschemas.c` | `xmlSchemaFormatNodeForError`, `xmlSchemaEvalErrorNodeType` — schema errors on HTML nodes |

The gain is larger than in the SQLite study (0 to 7 lines) because libxml2's suite leaves more uncovered,
but still small: most uncovered code is error handling and rarely used API, not option-pair code.

## 5. Round 2: coverage-directed tests

Asked for afterwards: more tests, with the goal of raising coverage further. Round 1 targeted option
**pairs**; round 2 targets the **largest uncovered code** of the default build, whatever option it
belongs to. Gap selection: uncovered lines per file in the default build's gcovr report after round 1.

| Uncovered lines (default build) | File | Generated file | What it tests |
|--:|---|---|---|
| 1,618 of 2,087 | `xmlwriter.c` | `gen_cov_writer.c` | every node kind of the xmlTextWriter API (memory, tree, doc and file writers), escaping, base64/binhex, DTD output, Latin-1 output; output is re-parsed and checked |
| 2,093 of 5,423 | `xpath.c` | `gen_cov_xpath.c` | 92 expressions with values from the XPath 1.0 spec: string/number/boolean functions, all axes, node tests, predicates, unions, `id()`, `lang()`, variables, an extension function, errors, node-set helpers |
| 1,897 of 3,844 | `tree.c` | `gen_cov_tree.c` | node creation and linking, text merging, properties with and without namespace, `xml:lang`/`xml:space`/`xml:base`, namespace search and reconciliation, DOM-wrap adoption, name validation, copies, line numbers, entity references |
| 1,184 of 2,590 | `xmlreader.c` | `gen_cov_reader.c` | node type sequence, attribute navigation, namespaces, inner/outer XML, Expand/Next, parser properties, DTD and XSD validation through the reader, walker |
| 3,814 + 1,090 | `xmlschemas.c`, `xmlschemastypes.c` | `gen_cov_schematypes.c` | lexical spaces and ranges of ~45 built-in types, date/duration order, canonical values, facets (pattern, length, digits, ranges, enumeration), list/union types, choice, wildcards, attribute defaults |
| 1,117 of 3,095 | `xmlregexp.c` | `gen_cov_regexp.c` | XSD regular expressions (classes, subtraction, Unicode categories and blocks, quantifiers, escapes, syntax errors), determinism, the automata API in push mode |
| 391 + 367 + 351 + 597 | `xmlsave.c`, `uri.c`, `encoding.c`, `debugXML.c` | `gen_cov_io.c` | RFC 3986/2396 reference resolution examples, URI parsing/escaping, save options and output encodings, UTF-16 and Latin-1 input, debug dumps |
| 807 of 2,644 | `valid.c` | `gen_cov_valid.c` | one document per XML 1.0 validity constraint, re-validation of the tree, the DTD query API |

### Coverage of round 2

Both rounds together raise the default build from 65.7% to **69.8%** of lines (+2,588) and from 54.5% to
57.7% of branches; every array configuration gains 3.9 to 7.2 points. Largest gains: `xmlwriter.c`
22% → 65%, `tree.c` 51% → 62%, `xpath.c` 61% → 68%.
→ [results/generated/coverage_ab.md](../../results/generated/coverage_ab.md)

### Validation of round 2

Every file was compiled and run on all 19 configurations (437 runs). Round-1 problems of these files,
all fixed with the reason in a comment next to the check:

| File | Problem | Kind |
|---|---|---|
| `gen_cov_writer` | expected `xmlTextWriterEndDTD` without a DTD to fail; it returns 0 | wrong expectation (LLM) |
| `gen_cov_xpath` | 4 counts miscounted by hand (ancestors are a set, forgot `<empty/>`, text nodes) | wrong expectation (LLM) |
| `gen_cov_xpath` | `number('1e3')`, string of 1e20 and 1e-6: expected the XPath 1.0 values; libxml2 deviates on purpose | spec deviation, now recorded as CHARACTERIZATION |
| `gen_cov_tree` | added a document fragment with `xmlAddChild` and freed it (DOM semantics); libxml2 links the fragment itself → double free, test crashed | invalid test (LLM) |
| `gen_cov_tree` | meaning of `inLine` in `xmlNodeListGetString` reversed; `xmlCopyNode` copy has no document | wrong expectation (LLM) |
| `gen_cov_reader` | inner XML re-declares the default namespace; element count off by one | wrong expectation (LLM) |
| `gen_cov_schematypes` | `ENTITY` without a document expected valid | wrong expectation (LLM) |
| `gen_cov_regexp` | counter-based automaton wired incorrectly; `a{2,1}` has no clear oracle (removed) | invalid test (LLM) |
| `gen_cov_io` | used RFC 3986 abnormal examples, but `xmlBuildURI` is documented as RFC 2396; byte length 7 for an 8-byte input; formatted output gave extra text | wrong expectation / invalid test (LLM) |
| `gen_cov_valid` | an `ANY` element held an undeclared child | wrong expectation (LLM) |

Kept failing on purpose (findings 4–6 in [docs/findings.md](../../docs/findings.md)):

| Check | What fails | Where |
|---|---|---|
| `gen_cov_xpath` p7 | `id('b3 b1')[1]` returns b3; XPath 1.0 requires document order (b1), and `(id('b3 b1'))[1]` does give b1 | every XPATH-on configuration |
| `gen_cov_regexp` am-8 | push-mode execution of a count transition crashes (NULL dereference, `xmlregexp.c:4048`) | every configuration (REGEXPS is always on) |
| `gen_cov_reader` 1.9b | `xmlTextReaderIsDefault` always returns 0 (`xmlreader.c:3558`), contrary to its documentation | every configuration |

## 6. Round 3: option-interaction tests (pairs and triples)

Asked for afterwards: "more 2-way and 3-way tests". Round 1 had one test per option **pair**, and
those tests mostly skipped the parts whose option was off. Round 3 targets **triples** and the
**option-off behaviour**: every file runs in every configuration and checks what a program is told
when an option it uses is missing (an error, a skip, or a silent wrong answer).

Gap selection: (a) the lines compiled or run only in non-default configurations (gcovr reports of all
19 builds compared with the default build: gzip output in `xmlIO.c`, `c14n.c`, HTML output in
`xmlsave.c`, the THREADS-off `globals.c` paths), and (b) public API that exists in every build but
whose meaning depends on an option (`XML_PARSE_DTDVALID`, `xmlSetDocCompressMode`, `XML_SAVE_AS_HTML`,
XInclude `xpointer`, error handlers).

| Options | File | What it tests |
|---|---|---|
| VALID (off) × parser options | `gen_int_valid_off.c` | `XML_PARSE_DTDVALID` on an invalid doc, DTD IDs/IDREFs and defaults without validation |
| XPATH × SCHEMAS × VALID | `gen_int_xpath_schemas_valid.c` | IDs from a DTD, from XSD validation and from Relax NG; XPath `id()` over each; duplicate IDs, dangling IDREFs |
| HTML × XPATH × VALID | `gen_int_html_xpath_valid.c` | HTML ids and `<a name>` as IDs, `id()` on HTML, DTD validation of HTML, HTML output when HTML is off |
| ZLIB × output × XPATH (C14N) × writer | `gen_int_zlib_output.c` | compressed output through `xmlSaveFile`, output buffers, the writer and C14N; plain output without ZLIB; `xmlReadFd` with `XML_PARSE_UNZIP` |
| VALID × SCHEMAS × XPATH (reader) | `gen_int_reader_valid_schemas.c` | DTD, XSD and Relax NG validation through the streaming reader, XPath on an expanded subtree |
| THREADS × VALID × XPATH × SCHEMAS | `gen_int_threads_valid_xpath.c` | 4 threads: DTD validation, DTD defaults, `id()`, one shared XSD; per-thread error handlers |
| XINCLUDE × XPATH × ZLIB | `gen_int_xinclude_xpath_zlib.c` | XPointer `xpointer()`/`element()` with and without XPATH, fallbacks, gzip resources |
| THREADS (off) × global settings | `gen_int_threads_off_globals.c` | error handlers and output settings installed before the first parse, each in a fresh process |

### Validation of round 3

Every file was compiled and run on all 19 configurations (152 runs) before the measured run. Problems,
all fixed with the reason in a comment next to the check:

| File | Problem | Kind |
|---|---|---|
| `gen_int_xpath_schemas_valid` | variable declared inside an XPATH-only block, did not compile without XPATH | invalid test (LLM) |
| `gen_int_xpath_schemas_valid` | expected XSD to reject a dangling `xs:IDREF`; libxml2 documents this rule as not implemented ("VAL TODO") | now CHARACTERIZATION |
| `gen_int_html_xpath_valid` | tree walk to find `<a>` was wrong | invalid test (LLM) |
| `gen_int_reader_valid_schemas` | one check was always true | invalid test (LLM), replaced by a skip |
| `gen_int_xinclude_xpath_zlib` | expected an error for `xpointer(count(...))`; libxml2 includes nothing | now CHARACTERIZATION |
| `gen_int_threads_off_globals` | the "after initialization" check ran before initialization | invalid test (LLM) |
| `gen_common.h` | `gen_quiet()` did not silence errors in THREADS-off builds (finding 8); it now calls `xmlInitParser()` first | harness fix, affects all rounds' stderr only |

Kept failing on purpose (they fail exactly in the configurations with the named option off):

| Check | Fails in | Finding |
|---|---|---|
| `valid_off-1.2`, `rvs-1.1` | the 9 VALID-off configurations | 7: invalid documents reported valid |
| `tvx-0.1`, `tog-1.0`–`1.3` | the 9 THREADS-off configurations | 8: settings made before the first parse are lost |
| `xxz-2.0`–`2.2` | the 9 XPATH-off configurations | 2: `xpointer()` silently includes nothing |
| `xsv-3.3` | the 4 configurations with SCHEMAS on and VALID off | 3: Relax NG accepts dangling IDREFs |

Findings in detail: [docs/findings.md](../../docs/findings.md). Results per file and configuration:
[results/generated/coverage_ab.md](../../results/generated/coverage_ab.md).

## 7. Round 4: coverage-directed tests, second pass (target 75%)

Asked for afterwards: raise line coverage of the default build to 75% with more tests. Round 3 had
shown that option-dependent code is small (66 lines are compiled only in non-default builds), so round 4
goes back to the method of round 2: list the largest blocks of library code still not run after rounds
1–3 (gcovr report of the default build) and write tests that reach them through the public API.
Target: 48,457 of 64,609 lines.

| File | What it tests | Lines it adds alone ¹ |
|---|---|--:|
| `gen_cov4_errors.c` | 77 malformed documents, namespace errors, the structured-error API, default handler output | ~160 |
| `gen_cov4_debug.c` | `debugXML` dumps, compiled XPath dumps, `xmlSchemaDump`, Relax NG dumps, catalog dumps | ~370 |
| `gen_cov4_parser.c` | SAX1 vs SAX2, SAX1 callbacks, push parser in chunks and reset, balanced chunks, parse in node context, parse options, context creators | ~470 |
| `gen_cov4_dom.c` | `xmlDOMWrap*` clone, adopt, remove and reconcile; namespace search; `xmlGetNodePath`; copying documents and DTDs | ~430 |
| `gen_cov4_catalog.c` | XML catalogs (every entry type, `xml:base`, groups, delegates, `nextCatalog`, `urn:publicid`), SGML catalogs, global and local catalogs | ~230 |
| `gen_cov4_schemas.c` | 45 invalid schemas rejected, identity constraints, substitution groups, `xsi:type`, `xsi:nil`, `block`, include/import/redefine, file/stream/element validation | ~580 |
| `gen_cov4_xpath.c` | node-set comparisons, axes, the namespace axis, string and number edge cases, the node-set and object API, the cache, invalid expressions | ~290 |
| `gen_cov4_regexp_pattern.c` | `\p{..}` categories, 58 `\p{Is..}` blocks, escapes, subtraction, determinism, `xmlPattern` matching, 11 malformed patterns | ~400 |
| `gen_cov4_misc.c` | canonical forms of built-in schema types, date/duration and whitespace comparisons, invalid lexical forms, URI parsing and building, writer DTD output, reader attribute navigation | ~500 |

¹ Measured one file at a time over rounds 1–3 on the default build; the files overlap, so the
column adds up to more than the round's total.

### Coverage of round 4

| Configurations | Line coverage, rounds 1–3 → 1–4 |
|---|---|
| default | 69.9% → **75.1%** (+3,375 lines; 48,516 / 64,609) |
| 2-way array (union of 6) | 69.9% → **75.2%** (+3,369) |
| 3-way array (union of 12) | 69.9% → **75.2%** (+3,369) |

The target was reached. What is left (16,093 lines on the default build) is mostly error handling: at
least 1,100 lines only report out-of-memory errors and can be reached only by making `malloc` fail.
Most of the rest are error messages for rare invalid inputs, deprecated API and rarely used features;
`xmlschemas.c` alone has 3,078 such lines.

### Validation of round 4

Every file was compiled and run on all 19 configurations (171 runs) before the measured run. Wrong
expectations written by the LLM, each fixed with the reason in a comment next to the check:

| File | Problem | Kind |
|---|---|---|
| several | `xmlReadMemory` lengths that counted the terminating NUL | invalid test (LLM) |
| `gen_cov4_schemas` | a selector with `//` in the middle of the path (not allowed by XSD) | invalid test (LLM) |
| `gen_cov4_schemas` | some "invalid" schemas were debatable; removed. Three real rules that libxml2 does not check (`minLength` > `maxLength`, Element Declarations Consistent, `xs:NOTATION` used directly) | removed / CHARACTERIZATION |
| `gen_cov4_regexp_pattern` | pattern counts: a namespaced `p:b` does not match `b`; a wrong sample for `\p{Cn}`; determinism results assumed too much | invalid test (LLM) / CHARACTERIZATION |
| `gen_cov4_xpath` | wrong counts for `/r/*` and `self::v`; Leading/Trailing semantics misread | invalid test (LLM) |
| `gen_cov4_misc` | times that wrap past midnight; `xs:string` has no stored value; writer output is indented | invalid test (LLM) |
| `gen_cov4_catalog` | Catalogs 1.1 `systemSuffix`/`uriSuffix` are not supported by libxml2; `ENTITY %pent` is not SGML catalog syntax | invalid test (LLM) |
| `gen_cov4_parser` | `xml:lang` pedantic checks reduced to clear-cut tags | invalid test (LLM) |
| `gen_cov4_dom` | `xmlDOMWrapCloneNode` returns 1 for non-element start nodes (documented) | invalid test (LLM) |

Kept failing on purpose:

| Check | Fails in | Finding |
|---|---|---|
| `dom-3.3` | all 19 configurations | 9: `xmlDOMWrapRemoveNode` with a context drops the namespace |
| `xp4-5.6` | the 10 XPATH-on configurations | 10: `xmlXPathLeading` uses item 1 instead of item 0 |
| `typ-2.5` | the 9 SCHEMAS-on configurations | 11: `xs:time` comparison across time zones |
| `par-1.2` | all 19 configurations | SAX1 does not normalize an `NMTOKENS` attribute (smaller observation, docs/findings.md §12) |

## 8. Running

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
