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

## 7. Smaller observations

- **runsuite and runxmlconf can "pass" with 0 tests.** runsuite when XPATH or SCHEMAS is off;
  runxmlconf always here, because the W3C conformance suite is not in the libxml2 repository.
- **XPath number formatting and parsing deviate from XPath 1.0 on purpose:** `number('1e3')` is 1000
  (XPath 1.0: NaN) and `string(1e20)` is `1e+20` (XPath 1.0: no exponent). Recorded in `gen_cov_xpath.c`.
- **Compressed input and schemas (characterization).** `xmlSchemaValidateFile()` ignores its `options`
  argument ("currently unused"), so since 2.14 (decompression is opt-in with `XML_PARSE_UNZIP`) it cannot
  validate a `.gz` instance, and `xmlSchemaNewParserCtxt()` cannot read a `.gz` schema. The HTML parser has no
  `UNZIP` option at all. Recorded by `gen_schemas_zlib.c` and `gen_html_zlib.c`; whether this is intended:
  *not verified*.

