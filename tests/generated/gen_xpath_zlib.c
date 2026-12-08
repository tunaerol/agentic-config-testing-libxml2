/* XPATH x ZLIB: XPath over documents read from gzip-compressed files.
 * Since 2.14 decompression is off unless XML_PARSE_UNZIP is given (parser.h). */
#include "gen_common.h"
#ifdef LIBXML_XPATH_ENABLED
#include <libxml/xpath.h>
#endif

int main(void) {
#if defined(LIBXML_ZLIB_ENABLED) && defined(LIBXML_XPATH_ENABLED)
    gen_quiet();
    gen_write_gz("xz.xml.gz", "<r><a>1</a><a>2</a><a>3</a></r>");
    xmlDocPtr d = xmlReadFile("xz.xml.gz", NULL, XML_PARSE_UNZIP);
    CHECK("xpath_zlib-1.0 gz file parsed with XML_PARSE_UNZIP", d != NULL);
    if (d) {
        xmlXPathContextPtr c = xmlXPathNewContext(d);
        xmlXPathObjectPtr o = xmlXPathEvalExpression(BAD_CAST "sum(/r/a)", c);
        CHECK("xpath_zlib-1.1 sum over decompressed content", o && xmlXPathCastToNumber(o) == 6);
        xmlXPathFreeObject(o); xmlXPathFreeContext(c); xmlFreeDoc(d);
    }
    /* parser.h: without XML_PARSE_UNZIP the compressed bytes are not decompressed. */
    d = xmlReadFile("xz.xml.gz", NULL, 0);
    CHECK("xpath_zlib-1.2 gz file rejected without XML_PARSE_UNZIP", d == NULL);
    xmlFreeDoc(d);
    /* xmlXPathEval on a doc from memory holding gzip bytes: never decompressed. */
    remove("xz.xml.gz");
#else
    GEN_SKIP("xpath_zlib-*", "needs XPATH and ZLIB");
#endif
    GEN_DONE("gen_xpath_zlib");
}
