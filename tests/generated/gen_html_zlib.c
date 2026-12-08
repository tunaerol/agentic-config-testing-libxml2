/* HTML x ZLIB: gzip-compressed HTML input. The XML parser decompresses only with
 * XML_PARSE_UNZIP (2.14+); the HTML parser has no such option (HTMLparser.h). */
#include "gen_common.h"
#ifdef LIBXML_HTML_ENABLED
#include <libxml/HTMLparser.h>
#endif

int main(void) {
#if defined(LIBXML_HTML_ENABLED) && defined(LIBXML_ZLIB_ENABLED)
    gen_quiet();
    gen_write_gz("hz.html.gz", "<html><body><p>compressed</p></body></html>");
    gen_write("hz.html", "<html><body><p>plain</p></body></html>");
    xmlDocPtr plain = htmlReadFile("hz.html", NULL, HTML_PARSE_NOERROR);
    CHECK("html_zlib-1.0 plain HTML file parses", plain != NULL);
    xmlFreeDoc(plain);
    /* CHARACTERIZATION: htmlReadFile on a .gz file. HTML_PARSE_* has no UNZIP bit
     * and htmlCtxtSetOptions masks XML_PARSE_UNZIP away, so the gzip bytes are fed
     * to the HTML parser undecompressed: the word 'compressed' must not appear. */
    xmlDocPtr gz = htmlReadFile("hz.html.gz", NULL, HTML_PARSE_NOERROR | XML_PARSE_UNZIP);
    xmlChar *txt = gz ? xmlNodeGetContent((xmlNodePtr) gz) : NULL;
    CHECK("html_zlib-1.1 gz HTML is not decompressed", txt == NULL || strstr((char *) txt, "compressed") == NULL);
    xmlFree(txt); xmlFreeDoc(gz);
    /* The same bytes are decompressed by the XML parser with XML_PARSE_UNZIP. */
    xmlDocPtr x = xmlReadFile("hz.html.gz", NULL, XML_PARSE_UNZIP);
    txt = x ? xmlNodeGetContent((xmlNodePtr) x) : NULL;
    CHECK("html_zlib-1.2 XML parser decompresses same file", txt && strcmp((char *) txt, "compressed") == 0);
    xmlFree(txt); xmlFreeDoc(x);
    remove("hz.html.gz"); remove("hz.html");
#else
    GEN_SKIP("html_zlib-*", "needs HTML and ZLIB");
#endif
    GEN_DONE("gen_html_zlib");
}
