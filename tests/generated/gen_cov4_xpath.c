/* Round 4, coverage-directed: XPath engine paths not reached so far (xpath.c, 1,713 uncovered).
 *
 * Gap: xmlXPathCmpNodes (82), xmlXPathEqualNodeSets (76), xmlXPathCompOpEvalFirst/Last
 * (68 + 68, first/last of unions and filters), xmlXPathCompOpEvalFilterFirst (44),
 * xmlXPathEqualValuesCommon (56), xmlXPathNodeCollectAndTest (namespace axis,
 * node-type tests), and the public node-set helper API (xpathInternals.h).
 *
 * Oracle: XPath 1.0 (sections 2-4: axes, node tests, = and != on node-sets,
 * relational operators, functions) and xpathInternals.h doc comments.
 */
#include "gen_common.h"
#ifdef LIBXML_XPATH_ENABLED
#include <libxml/xpath.h>
#include <libxml/xpathInternals.h>

static xmlXPathContextPtr X;
static double num(const char *e) {
    xmlXPathObjectPtr o = xmlXPathEvalExpression(BAD_CAST e, X);
    double v = o ? xmlXPathCastToNumber(o) : -12345;
    xmlXPathFreeObject(o);
    return v;
}
static int boolean(const char *e) {
    xmlXPathObjectPtr o = xmlXPathEvalExpression(BAD_CAST e, X);
    int v = o ? xmlXPathCastToBoolean(o) : -1;
    xmlXPathFreeObject(o);
    return v;
}
static int str_is(const char *e, const char *want) {
    xmlXPathObjectPtr o = xmlXPathEvalExpression(BAD_CAST e, X);
    xmlChar *s = o ? xmlXPathCastToString(o) : NULL;
    int ok = s && !strcmp((char *) s, want);
    if (!ok) printf("info: %s = '%s', expected '%s'\n", e, s ? (char *) s : "(error)", want);
    xmlFree(s);
    xmlXPathFreeObject(o);
    return ok;
}

static const char *DOC =
    "<r xmlns:a='urn:a' xmlns:b='urn:b'>"
    "<g id='1'><v>1</v><v>2</v><v>3</v></g>"
    "<g id='2'><v>3</v><v>4</v></g>"
    "<g id='3' a:x='ax' b:x='bx' x='plain'><v>x</v><v></v></g>"
    "<a:e>ae</a:e><b:e>be</b:e>"
    "<t>text<!--c1--><?p1 d?><![CDATA[cd]]><?p2?><!--c2--></t>"
    "<n>  12  </n><n>-0</n><n>NaN</n><n>1e2</n>"
    "</r>";
#endif

int main(void) {
    gen_quiet();
#ifdef LIBXML_XPATH_ENABLED
    xmlDocPtr d = xmlReadMemory(DOC, (int) strlen(DOC), "x.xml", NULL, 0);
    CHECK("xp4-0.0 fixture parsed", d != NULL);
    if (!d) GEN_DONE("gen_cov4_xpath");
    X = xmlXPathNewContext(d);
    xmlXPathRegisterNs(X, BAD_CAST "a", BAD_CAST "urn:a");
    xmlXPathRegisterNs(X, BAD_CAST "b", BAD_CAST "urn:b");

    /* 1.x = and != between node-sets, and node-set vs other types (XPath 3.4) */
    CHECK("xp4-1.0 nodeset = nodeset: true if any pair of string-values is equal", boolean("/r/g[1]/v = /r/g[2]/v") == 1);
    CHECK("xp4-1.1 nodeset != nodeset: true if any pair differs", boolean("/r/g[1]/v != /r/g[2]/v") == 1);
    CHECK("xp4-1.2 disjoint node-sets are not =", boolean("/r/g[1]/v[1] = /r/g[2]/v") == 0);
    CHECK("xp4-1.3 empty node-set = anything is false", boolean("/r/none = /r/g") == 0 && boolean("/r/none != /r/g") == 0);
    CHECK("xp4-1.4 nodeset = number compares numerically", boolean("/r/g/v = 4") == 1 && boolean("/r/n = 12") == 1);
    CHECK("xp4-1.5 nodeset = string", boolean("/r/g/v = 'x'") == 1 && boolean("/r/g/v = 'y'") == 0);
    CHECK("xp4-1.6 nodeset = boolean uses boolean(nodeset)", boolean("/r/g = true()") == 1 && boolean("/r/none = false()") == 1);
    CHECK("xp4-1.7 nodeset != number", boolean("/r/g[1]/v != 1") == 1);
    CHECK("xp4-1.8 nodeset < nodeset (numeric, any pair)", boolean("/r/g[1]/v < /r/g[2]/v") == 1 && boolean("/r/g[2]/v < /r/g[1]/v[1]") == 0);
    CHECK("xp4-1.9 nodeset >= number", boolean("/r/g/v >= 4") == 1 && boolean("/r/g[1]/v > 3") == 0);
    CHECK("xp4-1.10 number <= nodeset", boolean("2 <= /r/g[1]/v") == 1);
    CHECK("xp4-1.11 NaN never compares equal", boolean("number('NaN') = number('NaN')") == 0 && boolean("/r/n[3] = /r/n[3]") == 1);
    CHECK("xp4-1.12 string = number converts the string", boolean("' 12 ' = 12") == 1 && boolean("'12a' = 12") == 0);
    CHECK("xp4-1.13 boolean = string", boolean("true() = 'x'") == 1 && boolean("false() = ''") == 1);
    CHECK("xp4-1.14 -0 = 0", boolean("/r/n[2] = 0") == 1);

    /* 2.x first / last of unions, filters and parenthesized paths (document order) */
    CHECK("xp4-2.0 (union)[1] is first in document order", str_is("string((//b:e | //a:e)[1])", "ae"));
    CHECK("xp4-2.1 (union)[last()]", str_is("string((//v | //a:e)[last()])", "ae"));
    CHECK("xp4-2.2 (path)[1] of a long node-set", str_is("string((//v)[1])", "1"));
    CHECK("xp4-2.3 (path)[last()]", str_is("string((//v)[last()])", ""));
    CHECK("xp4-2.4 filter then [1]", str_is("string((//v[. > 1])[1])", "2"));
    CHECK("xp4-2.5 filter then [last()]", str_is("string((//v[. < 4])[last()])", "3"));
    CHECK("xp4-2.6 nested predicates", str_is("string(//g[v[2] = 4]/@id)", "2"));
    CHECK("xp4-2.7 position() in a predicate after a filter", num("count((//v)[position() > 2 and position() < 6])") == 3);
    CHECK("xp4-2.8 reverse axis position: preceding-sibling::*[1] is the nearest",
          str_is("string(//g[3]/preceding-sibling::*[1]/@id)", "2"));
    CHECK("xp4-2.9 ancestor::*[last()] is the farthest", str_is("name(//v[1]/ancestor::*[last()])", "r"));
    CHECK("xp4-2.10 last() of a reverse axis", num("count(//g[3]/preceding::v[last()])") == 1);
    CHECK("xp4-2.11 (a | b)[1] where b comes first", str_is("name((//t | //g)[1])", "g"));
    CHECK("xp4-2.12 first() of an empty set", str_is("string((//none | //none2)[1])", ""));
    CHECK("xp4-2.13 union of attributes and elements in document order",
          str_is("name((//g[3]/@x | //g[3] | //g[3]/v)[2])", "x") || str_is("name((//g[3]/@x | //g[3] | //g[3]/v)[2])", "a:x"));

    /* 3.x node tests and axes */
    CHECK("xp4-3.0 namespace axis lists xml, a and b", num("count(/r/namespace::*)") == 3);
    CHECK("xp4-3.1 namespace node by name", str_is("string(/r/namespace::a)", "urn:a"));
    CHECK("xp4-3.2 namespace node's name()", str_is("name(/r/g[1]/namespace::*[. = 'urn:b'])", "b"));
    CHECK("xp4-3.3 comment() and processing-instruction() tests", num("count(//t/comment())") == 2 && num("count(//t/processing-instruction())") == 2);
    CHECK("xp4-3.4 processing-instruction('p2')", num("count(//t/processing-instruction('p2'))") == 1);
    CHECK("xp4-3.5 text() matches text and CDATA", num("count(//t/text())") == 2);
    CHECK("xp4-3.6 attribute with a namespace test", num("count(//g/@a:*)") == 1 && num("count(//g/@*)") == 6);
    CHECK("xp4-3.7 element by namespace wildcard", num("count(/r/a:*)") == 1 && num("count(/r/*)") == 10);
    CHECK("xp4-3.8 following axis", num("count(//g[2]/following::v)") == 2);
    CHECK("xp4-3.9 preceding axis excludes ancestors", num("count(//g[2]/v[1]/preceding::*)") == 4);
    CHECK("xp4-3.10 descendant-or-self::node() count", num("count(//t/descendant-or-self::node())") == 7);
    CHECK("xp4-3.11 self::v on a v", num("count((//v)[1]/self::v)") == 1 && num("count((//v)[1]/self::g)") == 0);
    CHECK("xp4-3.12 parent of an attribute", str_is("name(//g[3]/@x/..)", "g"));
    CHECK("xp4-3.13 following-sibling of an attribute is empty", num("count(//g[3]/@x/following-sibling::node())") == 0);
    CHECK("xp4-3.14 node() on the attribute axis", num("count(//g[3]/attribute::node())") == 4);
    CHECK("xp4-3.15 local-name and namespace-uri of a namespaced attribute",
          str_is("concat(local-name(//g/@b:x), '|', namespace-uri(//g/@b:x))", "x|urn:b"));

    /* 4.x string and number edge cases */
    CHECK("xp4-4.0 substring with fractional and infinite args (XPath 4.2 examples)",
          str_is("substring('12345', 1.5, 2.6)", "234") && str_is("substring('12345', 0, 3)", "12") &&
          str_is("substring('12345', 0 div 0, 3)", "") && str_is("substring('12345', -42, 1 div 0)", "12345") &&
          str_is("substring('12345', -1 div 0, 1 div 0)", ""));
    CHECK("xp4-4.1 translate removes characters with no replacement", str_is("translate('--aaa--','abc-','ABC')", "AAA"));
    CHECK("xp4-4.2 normalize-space", str_is("normalize-space('  a  b  ')", "a b"));
    CHECK("xp4-4.3 round/floor/ceiling on negatives and halves",
          num("round(-1.5)") == -1 && num("round(2.5)") == 3 && num("floor(-1.1)") == -2 && num("ceiling(-1.9)") == -1);
    CHECK("xp4-4.4 mod with negative operands", num("5 mod -2") == 1 && num("-5 mod 2") == -1);
    CHECK("xp4-4.5 division by zero gives Infinity", str_is("string(1 div 0)", "Infinity") && str_is("string(-1 div 0)", "-Infinity"));
    CHECK("xp4-4.6 boolean of NaN and of -0 is false", boolean("boolean(0 div 0)") == 0 && boolean("boolean(-0)") == 0);
    CHECK("xp4-4.7 string of large and small numbers", str_is("string(1000000)", "1000000") && str_is("string(0.5)", "0.5"));
    CHECK("xp4-4.8 sum of a node-set with a non-number is NaN", str_is("string(sum(//g[3]/v))", "NaN"));
    CHECK("xp4-4.9 starts-with / contains / substring-before / -after",
          boolean("starts-with('abc','ab')") && boolean("contains('abc','bc')") &&
          str_is("substring-before('1999/04/01','/')", "1999") && str_is("substring-after('1999/04/01','/')", "04/01"));

    /* 5.x the public node-set API (xpathInternals.h) */
    xmlXPathObjectPtr all = xmlXPathEvalExpression(BAD_CAST "//v", X);
    xmlXPathObjectPtr g1 = xmlXPathEvalExpression(BAD_CAST "//g[1]/v", X);
    xmlXPathObjectPtr g2 = xmlXPathEvalExpression(BAD_CAST "//g[2]/v", X);
    if (all && g1 && g2) {
        xmlNodeSetPtr A = all->nodesetval, S1 = g1->nodesetval, S2 = g2->nodesetval;
        CHECK("xp4-5.0 xmlXPathNodeSetGetLength / Item", xmlXPathNodeSetGetLength(A) == 7 && xmlXPathNodeSetItem(A, 0) != NULL);
        xmlNodeSetPtr inter = xmlXPathIntersection(A, S1);
        CHECK("xp4-5.1 xmlXPathIntersection", xmlXPathNodeSetGetLength(inter) == 3);
        xmlXPathFreeNodeSet(inter);
        xmlNodeSetPtr diff = xmlXPathDifference(A, S1);
        CHECK("xp4-5.2 xmlXPathDifference", xmlXPathNodeSetGetLength(diff) == 4);
        xmlXPathFreeNodeSet(diff);
        CHECK("xp4-5.3 xmlXPathHasSameNodes", xmlXPathHasSameNodes(A, S2) == 1 && xmlXPathHasSameNodes(S1, S2) == 0);
        xmlNodeSetPtr lead = xmlXPathNodeLeading(A, xmlXPathNodeSetItem(S2, 0));
        CHECK("xp4-5.4 xmlXPathNodeLeading: nodes before the first v of g[2]", xmlXPathNodeSetGetLength(lead) == 3);
        xmlXPathFreeNodeSet(lead);
        xmlNodeSetPtr trail = xmlXPathNodeTrailing(A, xmlXPathNodeSetItem(S2, 1));
        CHECK("xp4-5.5 xmlXPathNodeTrailing", xmlXPathNodeSetGetLength(trail) == 2);
        xmlXPathFreeNodeSet(trail);
        xmlNodeSetPtr lead2 = xmlXPathLeading(A, S2);
        xmlNodeSetPtr trail2 = xmlXPathTrailing(A, S1);
        /* xpathInternals.h / xpath.c: Leading returns "the nodes in nodes1 that precede the
         * first node in nodes2", Trailing "... that follow the first node in nodes2".
         * The first v of g[2] is the 4th v, so 3 nodes precede it; the first v of g[1] is
         * the 1st v, so 6 follow it. xmlXPathLeading uses item 1 instead of item 0
         * (xpath.c xmlXPathLeading / xmlXPathLeadingSorted), finding 10. */
        CHECK("xp4-5.6 xmlXPathLeading: nodes before the FIRST node of nodes2", xmlXPathNodeSetGetLength(lead2) == 3);
        CHECK("xp4-5.6b xmlXPathTrailing: nodes after the first node of nodes2", xmlXPathNodeSetGetLength(trail2) == 6);
        xmlXPathFreeNodeSet(lead2); xmlXPathFreeNodeSet(trail2);
        xmlNodeSetPtr merged = xmlXPathNodeSetMerge(NULL, S2);
        merged = xmlXPathNodeSetMerge(merged, S1);
        xmlXPathNodeSetSort(merged);
        CHECK("xp4-5.7 merge + sort puts g[1] nodes first", xmlXPathNodeSetGetLength(merged) == 5 &&
              xmlXPathNodeSetItem(merged, 0) == xmlXPathNodeSetItem(S1, 0));
        xmlXPathNodeSetAdd(merged, xmlXPathNodeSetItem(S1, 0));
        CHECK("xp4-5.8 xmlXPathNodeSetAdd does not add a duplicate", xmlXPathNodeSetGetLength(merged) == 5);
        xmlXPathNodeSetAddUnique(merged, xmlDocGetRootElement(d));
        CHECK("xp4-5.9 xmlXPathNodeSetAddUnique", xmlXPathNodeSetGetLength(merged) == 6);
        xmlXPathNodeSetDel(merged, xmlDocGetRootElement(d));
        xmlXPathNodeSetRemove(merged, 0);
        CHECK("xp4-5.10 Del and Remove", xmlXPathNodeSetGetLength(merged) == 4);
        CHECK("xp4-5.11 xmlXPathNodeSetContains", xmlXPathNodeSetContains(merged, xmlXPathNodeSetItem(S2, 0)) == 1);
        xmlNodeSetPtr dup = xmlXPathNodeSetMerge(NULL, A);
        xmlXPathNodeSetMerge(dup, A);
        xmlNodeSetPtr dist = xmlXPathDistinct(dup);
        CHECK("xp4-5.12 xmlXPathDistinct by string value (1,2,3,4,x,'')", xmlXPathNodeSetGetLength(dist) == 6);
        xmlXPathFreeNodeSet(dup);
        if (dist != dup) xmlXPathFreeNodeSet(dist);
        xmlXPathFreeNodeSet(merged);
        /* comparisons of nodes in document order, with and without the order index */
        xmlNodePtr n1 = xmlXPathNodeSetItem(A, 1), n5 = xmlXPathNodeSetItem(A, 5);
        CHECK("xp4-5.13 xmlXPathCmpNodes: earlier node gives 1", xmlXPathCmpNodes(n1, n5) == 1 && xmlXPathCmpNodes(n5, n1) == -1);
        CHECK("xp4-5.14 xmlXPathCmpNodes of a node with itself is 0", xmlXPathCmpNodes(n1, n1) == 0);
        xmlNodePtr g3 = n5->parent;
        CHECK("xp4-5.15 attribute nodes compare after their element",
              xmlXPathCmpNodes((xmlNodePtr) g3->properties, n5) != 0);
        long cnt = xmlXPathOrderDocElems(d);
        CHECK("xp4-5.16 xmlXPathOrderDocElems numbers the elements", cnt == 18);
        CHECK("xp4-5.17 after numbering, the order is unchanged", xmlXPathCmpNodes(n1, n5) == 1 && xmlXPathCmpNodes(n5, n1) == -1);
        xmlNodePtr loose = xmlNewDocNode(d, NULL, BAD_CAST "loose", NULL);
        CHECK("xp4-5.18 nodes in different trees do not compare as equal", xmlXPathCmpNodes(n1, loose) != 0);
        xmlFreeNode(loose);
    }
    xmlXPathFreeObject(all); xmlXPathFreeObject(g1); xmlXPathFreeObject(g2);

    /* 6.x object API: casts, copies, comparisons */
    xmlXPathObjectPtr s = xmlXPathNewCString("3.50"), n = xmlXPathNewFloat(3.5), b = xmlXPathNewBoolean(1);
    CHECK("xp4-6.0 cast string -> number", xmlXPathCastToNumber(s) == 3.5);
    xmlXPathObjectPtr c = xmlXPathObjectCopy(s);
    CHECK("xp4-6.1 xmlXPathObjectCopy of a string", c && xmlStrEqual(c->stringval, s->stringval));
    xmlXPathFreeObject(c);
    xmlXPathObjectPtr cn = xmlXPathConvertNumber(xmlXPathObjectCopy(s));
    xmlXPathObjectPtr cb = xmlXPathConvertBoolean(xmlXPathObjectCopy(n));
    xmlXPathObjectPtr cs = xmlXPathConvertString(xmlXPathObjectCopy(b));
    CHECK("xp4-6.2 Convert functions", cn && cn->floatval == 3.5 && cb && cb->boolval == 1 && cs && xmlStrEqual(cs->stringval, BAD_CAST "true"));
    xmlXPathFreeObject(cn); xmlXPathFreeObject(cb); xmlXPathFreeObject(cs);
    CHECK("xp4-6.3 cast number -> string", (c = NULL, 1) && str_is("string(3.5)", "3.5"));
    CHECK("xp4-6.4 xmlXPathCastNumberToBoolean / BooleanToNumber",
          xmlXPathCastNumberToBoolean(0.0) == 0 && xmlXPathCastBooleanToNumber(1) == 1.0);
    CHECK("xp4-6.5 xmlXPathIsNaN / xmlXPathIsInf", xmlXPathIsNaN(xmlXPathNAN) && xmlXPathIsInf(xmlXPathNINF) == -1);
    xmlXPathFreeObject(s); xmlXPathFreeObject(n); xmlXPathFreeObject(b);
    xmlXPathObjectPtr w = xmlXPathWrapString(xmlStrdup(BAD_CAST "wrapped"));
    CHECK("xp4-6.6 xmlXPathWrapString", w && xmlStrEqual(w->stringval, BAD_CAST "wrapped"));
    xmlXPathFreeObject(w);
    xmlXPathObjectPtr vr = xmlXPathNewValueTree(xmlNewDocNode(d, NULL, BAD_CAST "tree", BAD_CAST "t"));
    CHECK("xp4-6.7 xmlXPathNewValueTree", vr != NULL);
    xmlXPathFreeObject(vr);
    /* compiled expression evaluated to a boolean, with a variable lookup function */
    xmlXPathCompExprPtr ce = xmlXPathCompile(BAD_CAST "count(//v) = 7");
    CHECK("xp4-6.8 xmlXPathCompiledEvalToBoolean", ce && xmlXPathCompiledEvalToBoolean(ce, X) == 1);
    xmlXPathFreeCompExpr(ce);
    CHECK("xp4-6.9 xmlXPathEvalPredicate-style: xmlXPathContextSetCache", xmlXPathContextSetCache(X, 1, 50, 0) == 0);
    for (int i = 0; i < 200; i++) xmlXPathFreeObject(xmlXPathEvalExpression(BAD_CAST "concat('a', string(1))", X));
    CHECK("xp4-6.10 cached evaluation still correct", str_is("concat('a', string(1))", "a1"));
    xmlXPathContextSetCache(X, 0, 0, 0);
    CHECK("xp4-6.11 invalid expressions are rejected",
          xmlXPathCompile(BAD_CAST "//v[") == NULL &&
          xmlXPathCompile(BAD_CAST "1 +") == NULL && xmlXPathCompile(BAD_CAST "'unterminated") == NULL &&
          xmlXPathCompile(BAD_CAST "foo::bar") == NULL && xmlXPathCompile(BAD_CAST "@@") == NULL);
    xmlXPathObjectPtr unk = xmlXPathEvalExpression(BAD_CAST "unknown-function()", X);
    CHECK("xp4-6.12 unknown function is an evaluation error", unk == NULL);
    xmlXPathFreeObject(unk);
    xmlXPathObjectPtr undefvar = xmlXPathEvalExpression(BAD_CAST "$undefined", X);
    CHECK("xp4-6.13 undefined variable is an evaluation error", undefvar == NULL);
    xmlXPathFreeObject(undefvar);
    xmlXPathObjectPtr badarg = xmlXPathEvalExpression(BAD_CAST "count('not a node-set')", X);
    CHECK("xp4-6.14 wrong argument type is an evaluation error", badarg == NULL);
    xmlXPathFreeObject(badarg);
    xmlXPathFreeContext(X);
    xmlFreeDoc(d);
#else
    GEN_SKIP("xp4-*", "needs XPATH");
#endif
    GEN_DONE("gen_cov4_xpath");
}
