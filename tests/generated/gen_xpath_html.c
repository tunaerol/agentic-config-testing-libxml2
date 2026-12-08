/* XPATH x HTML: XPath queries on documents built by the HTML parser.
 * Gap: no libxml2 test source is guarded on both LIBXML_XPATH_ENABLED and
 * LIBXML_HTML_ENABLED (tests/existing/feature-map.md). */
#include "gen_common.h"
#ifdef LIBXML_HTML_ENABLED
#include <libxml/HTMLparser.h>
#endif
#ifdef LIBXML_XPATH_ENABLED
#include <libxml/xpath.h>
#endif

#if defined(LIBXML_HTML_ENABLED) && defined(LIBXML_XPATH_ENABLED)
static double num(xmlDocPtr doc, const char *expr) {
    xmlXPathContextPtr c = xmlXPathNewContext(doc);
    xmlXPathObjectPtr o = xmlXPathEvalExpression(BAD_CAST expr, c);
    double v = o ? xmlXPathCastToNumber(o) : -1;
    xmlXPathFreeObject(o); xmlXPathFreeContext(c);
    return v;
}
static int str_is(xmlDocPtr doc, const char *expr, const char *want) {
    xmlXPathContextPtr c = xmlXPathNewContext(doc);
    xmlXPathObjectPtr o = xmlXPathEvalExpression(BAD_CAST expr, c);
    xmlChar *s = o ? xmlXPathCastToString(o) : NULL;
    int r = s && strcmp((char *) s, want) == 0;
    xmlFree(s); xmlXPathFreeObject(o); xmlXPathFreeContext(c);
    return r;
}
#endif

int main(void) {
#if defined(LIBXML_HTML_ENABLED) && defined(LIBXML_XPATH_ENABLED)
    /* Upper-case tags, implied </p>, no <head>: the HTML parser repairs all of it. */
    static const char html[] =
        "<HTML><BODY><P ID=first CLASS=x>One<P id=second>Two<TABLE><TR><TD>c</TABLE></BODY></HTML>";
    xmlDocPtr doc = htmlReadMemory(html, sizeof(html) - 1, "mem.html", NULL,
                                   HTML_PARSE_NOERROR | HTML_PARSE_NOWARNING);
    CHECK("xpath_html-1.0 document parsed", doc != NULL);
    /* HTMLparser.h: element and attribute names are lower-cased by the HTML parser. */
    CHECK("xpath_html-1.1 tags are lower-cased, //p finds 2", num(doc, "count(//p)") == 2);
    CHECK("xpath_html-1.2 XPath is case-sensitive, //P finds 0", num(doc, "count(//P)") == 0);
    CHECK("xpath_html-1.3 implied </p> closes first paragraph", str_is(doc, "string(//p[1])", "One"));
    CHECK("xpath_html-1.4 lower-cased attribute names", str_is(doc, "string(//p[1]/@class)", "x"));
    /* CHARACTERIZATION: the HTML parser registers id attributes as IDs, so id() works.
     * Revised in round 1: the first expectation was "Twoc", but <table> closes an open
     * <p> in HTML (the parser's auto-close rules), so the paragraph holds only "Two". */
    CHECK("xpath_html-1.5 id() finds HTML id attribute", str_is(doc, "string(id('second'))", "Two"));
    CHECK("xpath_html-1.7 <table> closes the open <p>", num(doc, "count(//p/table)") == 0);
    /* CHARACTERIZATION: libxml2's HTML parser does not insert <tbody>. */
    CHECK("xpath_html-1.6 no implied tbody", num(doc, "count(//tbody)") == 0 && num(doc, "count(//table/tr/td)") == 1);
    xmlFreeDoc(doc);
#else
    GEN_SKIP("xpath_html-*", "needs XPATH and HTML");
#endif
    GEN_DONE("gen_xpath_html");
}
