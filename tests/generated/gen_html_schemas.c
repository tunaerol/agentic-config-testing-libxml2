/* HTML x SCHEMAS: XML Schema validation of a document produced by the HTML parser
 * (document type XML_HTML_DOCUMENT_NODE, implied <html>/<body> elements). */
#include "gen_common.h"
#ifdef LIBXML_HTML_ENABLED
#include <libxml/HTMLparser.h>
#endif
#ifdef LIBXML_SCHEMAS_ENABLED
#include <libxml/xmlschemas.h>
#endif

int main(void) {
#if defined(LIBXML_HTML_ENABLED) && defined(LIBXML_SCHEMAS_ENABLED)
    gen_quiet();
    static const char xsd[] =
    "<xs:schema xmlns:xs='http://www.w3.org/2001/XMLSchema'>"
    " <xs:element name='html'><xs:complexType><xs:sequence>"
    "  <xs:element name='body'><xs:complexType><xs:sequence>"
    "   <xs:element name='p' type='xs:string' maxOccurs='unbounded'/>"
    "  </xs:sequence></xs:complexType></xs:element>"
    " </xs:sequence></xs:complexType></xs:element></xs:schema>";
    xmlSchemaParserCtxtPtr pc = xmlSchemaNewMemParserCtxt(xsd, sizeof(xsd) - 1);
    xmlSchemaPtr s = xmlSchemaParse(pc);
    xmlSchemaFreeParserCtxt(pc);
    CHECK("html_schemas-1.0 schema compiles", s != NULL);

    /* No <html>, no <body>: both are implied by the HTML parser (HTMLparser.h,
     * HTML_PARSE_NOIMPLIED turns this off). */
    static const char good[] = "<p>a<p>b";
    static const char bad[] = "<p>a<div>b</div>";
    xmlDocPtr d1 = htmlReadMemory(good, sizeof(good) - 1, "g.html", NULL, HTML_PARSE_NODEFDTD);
    xmlDocPtr d2 = htmlReadMemory(bad, sizeof(bad) - 1, "b.html", NULL, HTML_PARSE_NODEFDTD);
    xmlDocPtr d3 = htmlReadMemory(good, sizeof(good) - 1, "n.html", NULL,
                                  HTML_PARSE_NODEFDTD | HTML_PARSE_NOIMPLIED);
    CHECK("html_schemas-1.1 HTML document type", d1 && d1->type == XML_HTML_DOCUMENT_NODE);
    xmlSchemaValidCtxtPtr v = xmlSchemaNewValidCtxt(s);
    /* CHARACTERIZATION: the validator accepts an HTML document node. */
    CHECK("html_schemas-1.2 implied html/body validate", xmlSchemaValidateDoc(v, d1) == 0);
    CHECK("html_schemas-1.3 unexpected div is invalid", xmlSchemaValidateDoc(v, d2) > 0);
    CHECK("html_schemas-1.4 HTML_PARSE_NOIMPLIED: no html root, invalid", xmlSchemaValidateDoc(v, d3) != 0);
    xmlSchemaFreeValidCtxt(v);
    xmlFreeDoc(d1); xmlFreeDoc(d2); xmlFreeDoc(d3); xmlSchemaFree(s);
#else
    GEN_SKIP("html_schemas-*", "needs HTML and SCHEMAS");
#endif
    GEN_DONE("gen_html_schemas");
}
