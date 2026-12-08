/* Coverage round: xpath.c (61% of lines run by libxml2's own tests).
 * Oracle: the XPath 1.0 Recommendation (W3C, 1999); each expected value follows
 * from the function and axis definitions there. Expressions are evaluated
 * with string() semantics unless the table says otherwise. */
#include "gen_common.h"
#ifdef LIBXML_XPATH_ENABLED
#include <libxml/xpath.h>
#include <libxml/xpathInternals.h>

static const char doc_src[] =
"<?xml version='1.0'?>\n"
"<!DOCTYPE lib [<!ATTLIST book id ID #IMPLIED>]>\n"
"<lib xmlns:x='urn:x' xml:lang='en-GB'>"
"<!--c1--><?pi1 data?>"
"<book id='b1' year='1999' price='10.5'><title>Alpha</title><x:tag>t1</x:tag></book>"
"<book id='b2' year='2005' price='20'><title>  Beta   Gamma </title></book>"
"<book id='b3' year='2010' price='-3'><title>delta</title><note xml:lang='fr'>oui</note></book>"
"<empty/>"
"</lib>";

static xmlXPathContextPtr ctx;
static char *eval_str(const char *e) {
    xmlXPathObjectPtr o = xmlXPathEvalExpression(BAD_CAST e, ctx);
    if (!o) return NULL;
    xmlChar *s = xmlXPathCastToString(o);
    xmlXPathFreeObject(o);
    return (char *) s;
}
static void expect(const char *id, const char *e, const char *want) {
    char *got = eval_str(e);
    char name[300];
    snprintf(name, sizeof(name), "%s %s = '%s'", id, e, want);
    CHECK(name, got && strcmp(got, want) == 0);
    if (got && strcmp(got, want)) printf("     got '%s'\n", got);
    xmlFree(got);
}
static void my_upper(xmlXPathParserContextPtr pc, int nargs) {
    if (nargs != 1) { xmlXPathSetArityError(pc); return; }
    xmlChar *s = xmlXPathPopString(pc);
    for (xmlChar *p = s; p && *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 32;
    valuePush(pc, xmlXPathWrapString(s));
}
#endif

int main(void) {
#ifdef LIBXML_XPATH_ENABLED
    gen_quiet();
    xmlDocPtr d = xmlReadMemory(doc_src, sizeof(doc_src) - 1, "lib.xml", NULL, XML_PARSE_DTDATTR);
    CHECK("cov_xpath-0 parse", d != NULL);
    ctx = xmlXPathNewContext(d);
    xmlXPathRegisterNs(ctx, BAD_CAST "x", BAD_CAST "urn:x");
    xmlXPathRegisterVariable(ctx, BAD_CAST "limit", xmlXPathNewFloat(2000));
    xmlXPathRegisterVariable(ctx, BAD_CAST "who", xmlXPathNewCString("Beta"));
    xmlXPathRegisterFuncNS(ctx, BAD_CAST "upper", BAD_CAST "urn:x", my_upper);

    /* string functions (XPath 1.0, 4.2) */
    expect("s1", "concat('a', 1, true())", "a1true");
    expect("s2", "substring('12345', 1.5, 2.6)", "234");
    expect("s3", "substring('12345', 0, 3)", "12");
    expect("s4", "substring('12345', 0 div 0, 3)", "");
    expect("s5", "substring('12345', -42, 1 div 0)", "12345");
    expect("s6", "substring-before('1999/04/01', '/')", "1999");
    expect("s7", "substring-after('1999/04/01', '/')", "04/01");
    expect("s8", "substring-after('abc', 'z')", "");
    expect("s9", "translate('bar', 'abc', 'ABC')", "BAr");
    expect("s10", "translate('--aaa--', 'abc-', 'ABC')", "AAA");
    expect("s11", "normalize-space(//book[2]/title)", "Beta Gamma");
    expect("s12", "string-length('h\xc3\xa9llo')", "5");
    expect("s13", "contains(//book[1]/title, 'lph')", "true");
    expect("s14", "starts-with('libxml', 'lib')", "true");
    expect("s15", "string(//book[3]/title)", "delta");
    expect("s16", "x:upper(//book[3]/title)", "DELTA");
    /* number functions and arithmetic (4.4, 3.5) */
    expect("n1", "sum(//book/@price)", "27.5");
    expect("n2", "floor(-1.5)", "-2");
    expect("n3", "ceiling(-1.5)", "-1");
    expect("n4", "round(2.5)", "3");
    expect("n5", "round(-2.5)", "-2");
    expect("n6", "7 mod 3", "1");
    expect("n7", "-7 mod 3", "-1");
    expect("n8", "7 div 2", "3.5");
    expect("n9", "1 div 0", "Infinity");
    expect("n10", "-1 div 0", "-Infinity");
    expect("n11", "0 div 0", "NaN");
    expect("n12", "number('  12.50 ')", "12.5");
    /* Revised in round 1 (n13, n16, n17): XPath 1.0 does not allow exponents in number()
     * (production [30] Number) and requires string() of a number to be written without one
     * (4.2). libxml2 deviates on purpose in both directions; the checks now record its
     * behaviour (CHARACTERIZATION) and the deviation is listed in the README. */
    expect("n13", "number('1e3')", "1000");
    expect("n14", "count(//book[@year > $limit])", "2");
    expect("n15", "0.1 + 0.2 = 0.3", "false");
    expect("n16", "100000000000000000000", "1e+20");
    expect("n17", "0.000001", "1e-06");
    /* boolean and comparisons, incl. node-set vs. value (3.4) */
    expect("b1", "boolean(//nothing)", "false");
    expect("b2", "not(0)", "true");
    expect("b3", "//book/@year = 2005", "true");
    expect("b4", "//book/@year != 2005", "true");
    expect("b5", "//book/@price < 0", "true");
    expect("b6", "//book/@year > //book/@price", "true");
    expect("b7", "//title = $who", "false");
    expect("b8", "normalize-space(//book[2]/title) = 'Beta Gamma'", "true");
    expect("b9", "true() = 'false'", "true");
    expect("b10", "lang('en')", "false");
    expect("b11", "count(//*[lang('en')])", "9");   /* round 1: was 8, <empty/> forgotten */
    expect("b12", "count(//*[lang('fr')])", "1");
    /* axes and node tests (2.2, 2.3) */
    expect("a1", "count(//title/ancestor::*)", "4");   /* round 1: was 6, a node-set has no duplicates */
    expect("a2", "count(//book[2]/following-sibling::*)", "2");
    expect("a3", "count(//book[2]/preceding-sibling::*)", "1");
    expect("a4", "name(//book[2]/preceding-sibling::*[1])", "book");
    expect("a5", "count(//book[1]/following::*)", "6");
    expect("a6", "count(//book[3]/preceding::*)", "5");
    expect("a7", "count(/descendant-or-self::node())", "18");   /* round 1: was 21, miscounted */
    expect("a8", "count(//book[1]/descendant-or-self::*)", "3");
    expect("a9", "count(//book/attribute::*)", "9");
    expect("a10", "count(/lib/namespace::*)", "2");
    expect("a11", "count(//comment())", "1");
    expect("a12", "count(//processing-instruction('pi1'))", "1");
    expect("a13", "count(//processing-instruction('other'))", "0");
    expect("a14", "count(//text())", "5");   /* round 1: was 6, miscounted */
    expect("a15", "name(//title[.='delta']/parent::*/@id)", "id");
    expect("a16", "count(//book/self::book)", "3");
    expect("a17", "local-name(//x:tag)", "tag");
    expect("a18", "name(//x:tag)", "x:tag");
    expect("a19", "namespace-uri(//x:tag)", "urn:x");
    expect("a20", "count(//book[1]/ancestor-or-self::*)", "2");
    /* positions, unions, filters (2.4, 3.3) */
    expect("p1", "//book[last()]/@id", "b3");
    expect("p2", "//book[position() = 2]/@id", "b2");
    expect("p3", "count(//book | //title | //book)", "6");
    expect("p4", "(//book)[2]/title", "  Beta   Gamma ");
    expect("p5", "//book[title = 'Alpha']/following-sibling::book[1]/@id", "b2");
    expect("p6", "count(//book[@year >= 2005][@price > 0])", "1");
    /* FINDING (kept failing on purpose): XPath 1.0 3.3 filters a FilterExpr's node-set
     * in document order, so the first node of id('b3 b1') is b1. libxml2 returns b3 for
     * id('b3 b1')[1] but b1 for (id('b3 b1'))[1] and for id('b3 b1')/@id: the predicate
     * sees the IDs in argument order. See README, finding 5.5. */
    expect("p7", "id('b3 b1')[1]/@year", "1999");
    expect("p7b", "(id('b3 b1'))[1]/@year", "1999");
    expect("p8", "count(id('b1 b2 nope'))", "2");
    expect("p9", "string((//book/@year)[last()])", "2010");
    expect("p10", "count((//book)[position() > 1 and position() < 3])", "1");

    /* errors: undefined function / variable / bad syntax return NULL */
    xmlXPathObjectPtr bad = xmlXPathEvalExpression(BAD_CAST "nosuch()", ctx);
    CHECK("e1 unknown function is an error", bad == NULL); xmlXPathFreeObject(bad);
    bad = xmlXPathEvalExpression(BAD_CAST "$nope", ctx);
    CHECK("e2 unknown variable is an error", bad == NULL); xmlXPathFreeObject(bad);
    bad = xmlXPathEvalExpression(BAD_CAST "//book[", ctx);
    CHECK("e3 syntax error", bad == NULL); xmlXPathFreeObject(bad);
    bad = xmlXPathEvalExpression(BAD_CAST "substring('a')", ctx);
    CHECK("e4 wrong arity", bad == NULL); xmlXPathFreeObject(bad);

    /* node-set helpers of xpathInternals.h */
    xmlXPathObjectPtr all = xmlXPathEvalExpression(BAD_CAST "//book", ctx);
    xmlXPathObjectPtr first2 = xmlXPathEvalExpression(BAD_CAST "//book[position() < 3]", ctx);
    xmlNodeSetPtr inter = xmlXPathIntersection(all->nodesetval, first2->nodesetval);
    xmlNodeSetPtr diff = xmlXPathDifference(all->nodesetval, first2->nodesetval);
    CHECK("h1 intersection", xmlXPathNodeSetGetLength(inter) == 2);
    CHECK("h2 difference", xmlXPathNodeSetGetLength(diff) == 1);
    CHECK("h3 has same nodes", xmlXPathHasSameNodes(all->nodesetval, first2->nodesetval) == 1);
    xmlNodeSetPtr lead = xmlXPathNodeLeading(all->nodesetval, xmlXPathNodeSetItem(all->nodesetval, 2));
    CHECK("h4 leading", xmlXPathNodeSetGetLength(lead) == 2);
    xmlNodeSetPtr trail = xmlXPathNodeTrailing(all->nodesetval, xmlXPathNodeSetItem(all->nodesetval, 0));
    CHECK("h5 trailing", xmlXPathNodeSetGetLength(trail) == 2);
    xmlXPathFreeNodeSet(inter); xmlXPathFreeNodeSet(diff); xmlXPathFreeNodeSet(lead); xmlXPathFreeNodeSet(trail);
    CHECK("h6 cast node-set to boolean", xmlXPathCastToBoolean(all) == 1);
    CHECK("h7 cast number to string", strcmp((char *) eval_str("string(-0)"), "0") == 0);
    xmlXPathFreeObject(all); xmlXPathFreeObject(first2);

    /* compiled expression reused against another context node */
    xmlXPathCompExprPtr comp = xmlXPathCompile(BAD_CAST "count(*)");
    ctx->node = xmlFirstElementChild(xmlDocGetRootElement(d));
    xmlXPathObjectPtr o = xmlXPathCompiledEval(comp, ctx);
    CHECK("c1 compiled eval with context node", o && xmlXPathCastToNumber(o) == 2);
    xmlXPathFreeObject(o);
    CHECK("c2 compiled eval to boolean", xmlXPathCompiledEvalToBoolean(comp, ctx) == 1);
    xmlXPathFreeCompExpr(comp);
    ctx->node = NULL;
    CHECK("c3 xmlXPathOrderDocElems", xmlXPathOrderDocElems(d) > 0);
    expect("c4", "count(//book[1]/following::*)", "6");

    xmlXPathFreeContext(ctx);
    xmlFreeDoc(d);
#else
    GEN_SKIP("cov_xpath-*", "needs XPATH");
#endif
    GEN_DONE("gen_cov_xpath");
}
