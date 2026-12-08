/* HTML x VALID: DTD validation (valid.c) applied to a document from the HTML parser. */
#include "gen_common.h"
#ifdef LIBXML_HTML_ENABLED
#include <libxml/HTMLparser.h>
#endif
#ifdef LIBXML_VALID_ENABLED
#include <libxml/valid.h>
#endif

int main(void) {
#if defined(LIBXML_HTML_ENABLED) && defined(LIBXML_VALID_ENABLED)
    gen_quiet();
    gen_write("small.dtd",
        "<!ELEMENT html (body)>\n<!ELEMENT body (p+)>\n<!ELEMENT p (#PCDATA)>\n"
        "<!ATTLIST p id ID #IMPLIED>\n");
    xmlDtdPtr dtd = xmlParseDTD(NULL, BAD_CAST "small.dtd");
    CHECK("html_valid-1.0 external DTD parsed", dtd != NULL);
    static const char good[] = "<p id=a>x<p id=b>y";
    static const char dupid[] = "<p id=a>x<p id=a>y";
    static const char bad[] = "<p>x</p><span>y</span>";
    xmlDocPtr d1 = htmlReadMemory(good, sizeof(good) - 1, "g.html", NULL, HTML_PARSE_NODEFDTD);
    xmlDocPtr d2 = htmlReadMemory(dupid, sizeof(dupid) - 1, "d.html", NULL, HTML_PARSE_NODEFDTD);
    xmlDocPtr d3 = htmlReadMemory(bad, sizeof(bad) - 1, "b.html", NULL, HTML_PARSE_NODEFDTD);
    xmlValidCtxtPtr v = xmlNewValidCtxt();
    v->error = NULL; v->warning = NULL;
    /* valid.h: xmlValidateDtd returns 1 if valid, 0 otherwise. */
    CHECK("html_valid-1.1 implied html/body match the DTD", xmlValidateDtd(v, d1, dtd) == 1);
    CHECK("html_valid-1.2 element not in DTD is invalid", xmlValidateDtd(v, d3, dtd) == 0);
    /* XML 1.0 VC "ID": IDs must be unique; the HTML parser already registered id="a". */
    CHECK("html_valid-1.3 duplicate HTML id is invalid", xmlValidateDtd(v, d2, dtd) == 0);
    /* An HTML document has no DTD of its own here; validating it needs one. */
    CHECK("html_valid-1.4 xmlValidateDocument without DTD fails", xmlValidateDocument(v, d1) == 0);
    xmlFreeValidCtxt(v);
    xmlFreeDoc(d1); xmlFreeDoc(d2); xmlFreeDoc(d3); xmlFreeDtd(dtd);
    remove("small.dtd");
#else
    GEN_SKIP("html_valid-*", "needs HTML and VALID");
#endif
    GEN_DONE("gen_html_valid");
}
