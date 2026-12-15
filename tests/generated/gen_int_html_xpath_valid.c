/* Round 3, 3-way interaction: HTML x XPATH x VALID (+ serialization when HTML is off).
 *
 * HTML documents get IDs from the "id" attribute (valid.c xmlIsID: HTML
 * documents), XPath id() must find them, and DTD validation must not
 * accept an HTML document without a DTD. Part 4 runs in every build: it
 * asks the serializer for HTML output, which must work with HTML and must
 * fail with an error (not write XML) without it.
 *
 * Oracle: valid.h xmlIsID ("in HTML, id is an ID"), XPath 1.0 4.1,
 * xmlsave.h XML_SAVE_AS_HTML / XML_SAVE_AS_XML, HTMLtree.h.
 */
#include "gen_common.h"
#include <libxml/xmlsave.h>
#include <libxml/valid.h>
#ifdef LIBXML_HTML_ENABLED
#include <libxml/HTMLparser.h>
#include <libxml/HTMLtree.h>
#endif
#ifdef LIBXML_XPATH_ENABLED
#include <libxml/xpath.h>
#endif

static xmlNodePtr find(xmlNodePtr n, const char *name) {
    for (; n; n = n->next) {
        if (n->type == XML_ELEMENT_NODE && xmlStrEqual(n->name, BAD_CAST name)) return n;
        xmlNodePtr r = find(n->children, name);
        if (r) return r;
    }
    return NULL;
}

static const char *PAGE =
    "<html><body><div id='main'><p id='p1' class='x'>one</p><p id='p2'>two</p>"
    "<a name='anchor'>link</a></div></body></html>";

int main(void) {
    gen_quiet();
#ifdef LIBXML_HTML_ENABLED
    htmlDocPtr h = htmlReadMemory(PAGE, (int) strlen(PAGE), "p.html", NULL,
                                  HTML_PARSE_NOERROR | HTML_PARSE_NOWARNING);
    CHECK("hxv-1.0 HTML page parsed", h != NULL);
    if (h) {
        xmlAttrPtr p2 = xmlGetID(h, BAD_CAST "p2");
        CHECK("hxv-1.1 HTML id attribute registered as ID", p2 != NULL);
        CHECK("hxv-1.2 xmlIsID: id on an HTML element is an ID",
              p2 && xmlIsID(h, p2->parent, p2) == 1);
        xmlNodePtr a = find(xmlDocGetRootElement(h), "a");
        /* valid.c: in HTML, "name" on <a> is also treated as an ID */
        xmlAttrPtr nm = a ? xmlHasProp(a, BAD_CAST "name") : NULL;
        CHECK("hxv-1.3 xmlIsID: name on <a> counts as ID in HTML", nm && xmlIsID(h, a, nm) == 1);
#ifdef LIBXML_XPATH_ENABLED
        xmlXPathContextPtr c = xmlXPathNewContext(h);
        xmlXPathObjectPtr o = xmlXPathEvalExpression(BAD_CAST "string(id('p2'))", c);
        CHECK("hxv-2.0 XPath id() on an HTML document (HTML x XPATH)",
              o && o->stringval && xmlStrEqual(o->stringval, BAD_CAST "two"));
        xmlXPathFreeObject(o);
        o = xmlXPathEvalExpression(BAD_CAST "count(id('main')//p[@class])", c);
        CHECK("hxv-2.1 id() then descendant step with predicate", o && xmlXPathCastToNumber(o) == 1);
        xmlXPathFreeObject(o);
        o = xmlXPathEvalExpression(BAD_CAST "count(//P)", c);
        CHECK("hxv-2.2 HTML element names are lower-cased: //P matches nothing", o && xmlXPathCastToNumber(o) == 0);
        xmlXPathFreeObject(o);
        xmlXPathFreeContext(c);
#else
        GEN_SKIP("hxv-2.*", "needs XPATH");
#endif
#ifdef LIBXML_VALID_ENABLED
        /* An HTML document without a DOCTYPE has no DTD to validate against. */
        xmlValidCtxtPtr v = xmlNewValidCtxt();
        CHECK("hxv-3.0 xmlValidateDocument fails on HTML without a DTD (HTML x VALID)",
              xmlValidateDocument(v, h) == 0);
        xmlFreeValidCtxt(v);
#else
        GEN_SKIP("hxv-3.0", "needs VALID");
#endif
        /* 3.1: HTML document saved as XML (xmlsave.h XML_SAVE_AS_XML) */
        xmlBufferPtr b = xmlBufferCreate();
        xmlSaveCtxtPtr sc = xmlSaveToBuffer(b, "UTF-8", XML_SAVE_AS_XML | XML_SAVE_NO_DECL);
        xmlSaveDoc(sc, h);
        xmlSaveClose(sc);
        CHECK("hxv-3.1 HTML doc saved AS_XML keeps the ids",
              strstr((const char *) xmlBufferContent(b), "id=\"p2\"") != NULL);
        xmlBufferFree(b);
        xmlFreeDoc(h);
    }
#else
    GEN_SKIP("hxv-1.* 2.* 3.*", "needs HTML");
#endif

    /* 4.x every build: ask for HTML serialization of an HTML-typed document */
    xmlDocPtr d = xmlNewDoc(NULL);
    d->type = XML_HTML_DOCUMENT_NODE;   /* what htmlNewDoc sets */
    xmlNodePtr root = xmlNewDocNode(d, NULL, BAD_CAST "html", NULL);
    xmlDocSetRootElement(d, root);
    xmlNewChild(root, NULL, BAD_CAST "br", NULL);
    xmlBufferPtr b = xmlBufferCreate();
    xmlSaveCtxtPtr sc = xmlSaveToBuffer(b, "UTF-8", XML_SAVE_AS_HTML);
    int r = sc ? xmlSaveDoc(sc, d) : -2;
    int closed = sc ? xmlSaveClose(sc) : -2;
#ifdef LIBXML_HTML_ENABLED
    CHECK("hxv-4.0 HTML serialization succeeds with HTML", r >= 0 && closed >= 0);
    CHECK("hxv-4.1 <br> written as an HTML empty element (no '/>')",
          strstr((const char *) xmlBufferContent(b), "<br>") != NULL);
#else
    /* Without the HTML module, xmlsave.c returns -1 for HTML output. */
    CHECK("hxv-4.0 HTML serialization reports an error without HTML", r < 0);
    CHECK("hxv-4.1 nothing is written without HTML", xmlBufferLength(b) == 0);
    (void) closed;
#endif
    xmlBufferFree(b);
    xmlFreeDoc(d);
    GEN_DONE("gen_int_html_xpath_valid");
}
