/* SCHEMAS x ZLIB: compressed schema files and compressed instance documents. */
#include "gen_common.h"
#ifdef LIBXML_SCHEMAS_ENABLED
#include <libxml/xmlschemas.h>
#endif

int main(void) {
#if defined(LIBXML_SCHEMAS_ENABLED) && defined(LIBXML_ZLIB_ENABLED)
    gen_quiet();
    static const char xsd[] =
    "<xs:schema xmlns:xs='http://www.w3.org/2001/XMLSchema'>"
    " <xs:element name='n' type='xs:int'/></xs:schema>";
    gen_write("s.xsd", xsd);
    gen_write_gz("s.xsd.gz", xsd);
    gen_write_gz("i.xml.gz", "<n>42</n>");
    gen_write("i.xml", "<n>42</n>");

    xmlSchemaParserCtxtPtr pc = xmlSchemaNewParserCtxt("s.xsd");
    xmlSchemaPtr s = xmlSchemaParse(pc); xmlSchemaFreeParserCtxt(pc);
    CHECK("schemas_zlib-1.0 plain schema file", s != NULL);
    xmlSchemaValidCtxtPtr v = xmlSchemaNewValidCtxt(s);
    CHECK("schemas_zlib-1.1 plain instance file valid", xmlSchemaValidateFile(v, "i.xml", 0) == 0);

    /* Decompression of a parsed document is opt-in (XML_PARSE_UNZIP); a document read
     * that way validates like the plain one. */
    xmlDocPtr d = xmlReadFile("i.xml.gz", NULL, XML_PARSE_UNZIP);
    CHECK("schemas_zlib-1.2 gz instance read with UNZIP is valid", d && xmlSchemaValidateDoc(v, d) == 0);
    xmlFreeDoc(d);
    /* CHARACTERIZATION: xmlSchemaValidateFile's 'options' argument is "currently unused"
     * (xmlschemas.c), so there is no way to request decompression: the gz instance is
     * not accepted. */
    CHECK("schemas_zlib-1.3 xmlSchemaValidateFile does not decompress", xmlSchemaValidateFile(v, "i.xml.gz", 0) != 0);
    /* CHARACTERIZATION: a gz schema file given to xmlSchemaNewParserCtxt. */
    pc = xmlSchemaNewParserCtxt("s.xsd.gz");
    xmlSchemaPtr sgz = xmlSchemaParse(pc); xmlSchemaFreeParserCtxt(pc);
    CHECK("schemas_zlib-1.4 gz schema file is not decompressed", sgz == NULL);
    xmlSchemaFree(sgz);
    xmlSchemaFreeValidCtxt(v); xmlSchemaFree(s);
    remove("s.xsd"); remove("s.xsd.gz"); remove("i.xml.gz"); remove("i.xml");
#else
    GEN_SKIP("schemas_zlib-*", "needs SCHEMAS and ZLIB");
#endif
    GEN_DONE("gen_schemas_zlib");
}
