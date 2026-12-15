# Findings in detail

Detailed explanations of the failures and bugs summarised in the [README](../README.md#4-what-we-found).
"Found by" says which part of the study exposed each one.


## 1. XHTML serialization tests assume the HTML module · *found by both covering arrays*

`runtest` fails on `test/xhtml1`, `test/xhtmlcomp` (and `test/valid/xhtml1.xhtml` when VALID is on)
in every configuration with HTML off. The XHTML compatibility rules of the serializer
(`xhtmlNodeDumpOutput`, `xmlsave.c:1302`) are compiled only with `LIBXML_HTML_ENABLED`. Without them a
document with an XHTML doctype is written as plain XML: the `xmlns="http://www.w3.org/1999/xhtml"`
declaration and the `<meta http-equiv>` element are not added, `<p></p>` becomes `<p/>` and
`<img ... />` becomes `<img .../>`. The expected outputs in `result/` assume the HTML module and the
tests are not guarded. This is a test-suite guard gap, like the SQLite FTS5/FTS3 one (SQLite finding 4.1).

## 2. Without XPATH, XInclude with `xpointer()` silently includes nothing · *found by both covering arrays*

With `--without-xpath`, configure also turns XPointer off (`configure.ac`, "Disable dependent modules"),
but XInclude stays on. An include such as `href="something.xml#xpointer(//p)"` is then **replaced by
nothing, with no error and exit code 0** (`xmllint --xinclude test/XInclude/docs/nodes.xml`). In
`xinclude.c:1207` the whole XPointer branch is inside `#ifdef LIBXML_XPTR_ENABLED`, and there is no
`#else` that reports the unsupported fragment. libxml2's tests catch it only as a wrong output
(`runtest` XInclude groups, 30 errors in every XPATH-off row); the xmllint shell scripts fail for the
same reason (`cd //e` needs XPath). Whether libxml2's developers regard the silent drop as a defect: *not verified*.

## 3. Relax NG accepts dangling IDREFs when VALID is off · *found only by the 3-way array*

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

## 4. `id('b3 b1')[1]` selects b3 instead of b1 · *found by the coverage-directed AI tests*

XPath 1.0 (3.3) filters the node-set of a filter expression in **document order**, so the first node of
`id('b3 b1')` is b1, whichever order the IDs are written in. libxml2 returns b3 for `id('b3 b1')[1]`
and `id('b3 b1')[position()=1]`, but b1 for `(id('b3 b1'))[1]`, for `id('b3 b1')/@id` and for
`id('b3 b1')[last()]`, so the predicate sees the IDs in argument order. Independent of the options
(every XPATH-on build). Whether it is already known upstream: *not verified* (libxml2's issue tracker
could not be reached from the build environment).

## 5. Push-mode regular-expression execution crashes on a count transition · *found by the coverage-directed AI tests*

An automaton with a counted transition (`xmlAutomataNewCountTrans`, min 1, max 3) compiles, but
`xmlRegExecPushString` crashes with a NULL pointer dereference on the second token
(`xmlRegExecPushStringInternal`, `xmlregexp.c:4048`: `exec->inputStack` is used, but it exists only
in the non-push mode). Reproduced with AddressSanitizer. The function is marked *"@deprecated Internal
function, don't use"*, and libxml2's own schema code uses the `...CountTrans2` variant, so ordinary users
are probably not affected. Independent of the options.

## 6. `xmlTextReaderIsDefault` is a stub · *found by the coverage-directed AI tests*

Documented as returning 1 for an attribute *"generated from the default value defined in the DTD or
schema"*, but the implementation always returns 0 (`xmlreader.c:3558`).

## 7. With VALID off, `XML_PARSE_DTDVALID` reports every document as valid · *found by the round-3 tests (both arrays)*

`XML_PARSE_DTDVALID` and the reader's `XML_PARSER_VALIDATE` exist in every build. Without the VALID
module, parsing an invalid document with this option sets `ctxt->valid = 1`, and
`xmlTextReaderIsValid()` returns 1, with no error or warning. A program cannot tell "valid" from "never
validated". Cause: `parser.c:13230` sets `ctxt->validate` from the option, but every validation call
in `SAX2.c` and `xmlreader.c` is inside `#ifdef LIBXML_VALID_ENABLED`, and the `valid` flag starts at 1.
`xmlHasFeature(XML_WITH_VALID)` does return 0, so a careful program can check first.
Tests: `gen_int_valid_off.c` (check 1.2) and `gen_int_reader_valid_schemas.c` (check 1.1) fail in all
9 VALID-off configurations and pass in the other 10.

## 8. With THREADS off, settings made before the first parse are lost · *found by the round-3 tests (both arrays)*

libxml2 initializes itself on first use, so a program may install an error handler (or set a global
such as `xmlTreeIndentString` or `xmlSaveNoEmptyTags`) before its first parse. With THREADS on this
works. With THREADS off, the handler and the settings are **silently reset** when the library
initializes: errors go to stderr instead of the handler, and formatting settings are ignored.
Cause: in the THREADS-off branch of `globals.c`, `xmlGetThreadLocalStorage()` returns the static
`globalState` without calling `xmlInitParser()` first (the threaded branch does call it). The first
parse then runs `xmlInitGlobalsInternal()`, which calls `xmlInitGlobalState(&globalState)` and
overwrites what the program stored. Reproduced with a 15-line program: 0 handler calls with THREADS
off, 1 with THREADS on, and 1 in both when `xmlInitParser()` is called first.
Tests: `gen_int_threads_off_globals.c` (checks 1.0–1.3, each in a fresh process) and
`gen_int_threads_valid_xpath.c` (check 0.1) fail in all 9 THREADS-off configurations and pass in the other 10.

## 9. `xmlDOMWrapRemoveNode` with a context drops the node's namespace · *found by the round-4 tests*

`xmlDOMWrapRemoveNode` is documented to keep a removed subtree's namespace references valid by
moving them to `doc->oldNs`. That works when the context argument is NULL. When a DOM-wrapper
context is passed, the branch for it is empty (comment "User defined.") and the code then sets
`node->ns = NULL` (`tree.c`, `xmlDOMWrapRemoveNode`). The element silently loses its namespace,
so `s:s2` in `urn:src` becomes `s2` in no namespace. The function carries the note "This function
was not intensively tested". Test: `gen_cov4_dom.c` check 3.3, fails in every configuration.

## 10. `xmlXPathLeading` uses the second node instead of the first · *found by the round-4 tests*

`xmlXPathLeading(nodes1, nodes2)` is documented to return "the nodes in nodes1 that precede the
first node in nodes2". Both `xmlXPathLeading` and `xmlXPathLeadingSorted` pass
`xmlXPathNodeSetItem(nodes2, 1)`, the second node, while the matching `Trailing` functions use item 0
(`xpath.c`). Result: one node too many, and when `nodes2` has a single node, item 1 does not exist.
These functions implement EXSLT `set:leading()`, used by libxslt. Test: `gen_cov4_xpath.c` check 5.6,
fails in every XPATH-on configuration.

## 11. `xs:time` values in different time zones do not compare correctly · *found by the round-4 tests*

XML Schema orders `time` values as `dateTime` values on one reference day, so `13:00:00-02:00` and
`15:00:00Z` are the same instant. `xmlSchemaCompareValues` returns 1 (greater) for this pair, and
also for `10:00:00-02:00` vs `12:00:00Z`; the same comparison as `dateTime` correctly returns 0.
The difference is in `xmlSchemaCompareDates` (`xmlschemastypes.c`), which normalizes the zoned value
with a date addition and then compares day numbers that a time value should not have (cause not
verified in detail). Effect: facets such as `maxInclusive` and identity constraints on `xs:time`
values with time zones can give wrong results. Test: `gen_cov4_misc.c` check 2.5, fails in all 9
SCHEMAS-on configurations.

## 12. Smaller observations

- **runsuite and runxmlconf can "pass" with 0 tests.** runsuite when XPATH or SCHEMAS is off;
  runxmlconf always here, because the W3C conformance suite is not in the libxml2 repository.
- **XPath number formatting and parsing deviate from XPath 1.0 on purpose:** `number('1e3')` is 1000
  (XPath 1.0: NaN) and `string(1e20)` is `1e+20` (XPath 1.0: no exponent). Recorded in `gen_cov_xpath.c`.
- **Compressed input and schemas (characterization).** `xmlSchemaValidateFile()` ignores its `options`
  argument ("currently unused"), so since 2.14 (decompression is opt-in with `XML_PARSE_UNZIP`) it cannot
  validate a `.gz` instance, and `xmlSchemaNewParserCtxt()` cannot read a `.gz` schema. The HTML parser has no
  `UNZIP` option at all. Recorded by `gen_schemas_zlib.c` and `gen_html_zlib.c`; whether this is intended:
  *not verified*.
- **XML Schema does not check IDREF targets.** A dangling `xs:IDREF` is accepted. The rule
  (Validation Root Valid (ID/IDREF)) is marked "VAL TODO" in `xmlschemas.c`, so it is a known gap.
  Recorded as CHARACTERIZATION in `gen_int_xpath_schemas_valid.c` (2.6).
- **An XInclude `xpointer()` that returns a number includes nothing, with no error.** The XPointer
  Framework treats a pointer that identifies nothing as an error. Recorded as CHARACTERIZATION in
  `gen_int_xinclude_xpath_zlib.c` (3.2).
- **SAX1 mode does not normalize attribute values by declared type.** With `XML_PARSE_SAX1`, an
  `NMTOKENS` attribute keeps its extra spaces (SAX2 normalizes it, as XML 1.0 3.3.3 requires). SAX1 is
  deprecated. Test: `gen_cov4_parser.c` 1.2 (kept failing).
- **Gaps in XML Schema checks.** libxml2 compiles a restriction with `minLength` > `maxLength`, two local
  elements with the same name and different types in one content model, and `xs:NOTATION` used directly.
  XML Schema forbids all three. Recorded as CHARACTERIZATION in `gen_cov4_schemas.c` (0.0–0.2).
- **Canonical form of special doubles.** `xmlSchemaGetCanonValue` gives `inf`, `-inf`, `nan`; XML Schema's
  canonical forms are `INF`, `-INF`, `NaN`. CHARACTERIZATION in `gen_cov4_misc.c`.
- **`xmlRegexpIsDeterminist` is approximate for character classes**, in both directions (for example
  `\wa|\db` is reported deterministic although `\w` includes digits). Nested class subtraction
  `[\w-[\d-[5]]]` does not match `5`. An unknown block name `\p{IsXyz}` compiles. CHARACTERIZATION in
  `gen_cov4_regexp_pattern.c`.
- **`xmlConvertSGMLCatalog` converts nothing** (deprecated internal function; it passes `&catal` to its
  callback). CHARACTERIZATION in `gen_cov4_catalog.c`.
- **`xmlSaveUri` percent-encodes `:` in a path without authority** (`urn:a:b` becomes `urn:a%3Ab`), which
  RFC 3986 does not require. CHARACTERIZATION in `gen_cov4_misc.c`.
