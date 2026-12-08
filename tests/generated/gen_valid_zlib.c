/* VALID x ZLIB: DTD validation of compressed documents, and a compressed external DTD. */
#include "gen_common.h"

int main(void) {
#if defined(LIBXML_VALID_ENABLED) && defined(LIBXML_ZLIB_ENABLED)
    gen_quiet();
    const char *dtd = "<!ELEMENT r (a+)>\n<!ELEMENT a (#PCDATA)>\n";
    gen_write("v.dtd", dtd);
    gen_write_gz("v.dtd.gz", dtd);
    gen_write_gz("ok.xml.gz", "<!DOCTYPE r SYSTEM 'v.dtd'><r><a>1</a></r>");
    gen_write_gz("bad.xml.gz", "<!DOCTYPE r SYSTEM 'v.dtd'><r><b/></r>");
    gen_write("extgz.xml", "<!DOCTYPE r SYSTEM 'v.dtd.gz'><r><a>1</a></r>");

    xmlParserCtxtPtr c = xmlNewParserCtxt();
    xmlDocPtr d = xmlCtxtReadFile(c, "ok.xml.gz", NULL, XML_PARSE_UNZIP | XML_PARSE_DTDVALID);
    CHECK("valid_zlib-1.0 compressed valid document", d && c->valid == 1);
    xmlFreeDoc(d);
    d = xmlCtxtReadFile(c, "bad.xml.gz", NULL, XML_PARSE_UNZIP | XML_PARSE_DTDVALID);
    CHECK("valid_zlib-1.1 compressed invalid document", d && c->valid == 0);
    xmlFreeDoc(d);
    /* CHARACTERIZATION: with XML_PARSE_UNZIP the external DTD subset is loaded with the
     * same options (parserInternals.c passes UNZIP to every input it opens), so a
     * compressed DTD file is decompressed too. */
    d = xmlCtxtReadFile(c, "extgz.xml", NULL, XML_PARSE_UNZIP | XML_PARSE_DTDVALID);
    CHECK("valid_zlib-1.2 gz external DTD used with UNZIP", d && c->valid == 1);
    xmlFreeDoc(d);
    /* Without UNZIP the gz DTD is not decompressed, so validation cannot succeed. */
    d = xmlCtxtReadFile(c, "extgz.xml", NULL, XML_PARSE_DTDVALID);
    CHECK("valid_zlib-1.3 gz external DTD rejected without UNZIP", d == NULL || c->valid == 0);
    xmlFreeDoc(d);
    xmlFreeParserCtxt(c);
    remove("v.dtd"); remove("v.dtd.gz"); remove("ok.xml.gz"); remove("bad.xml.gz"); remove("extgz.xml");
#else
    GEN_SKIP("valid_zlib-*", "needs VALID and ZLIB");
#endif
    GEN_DONE("gen_valid_zlib");
}
