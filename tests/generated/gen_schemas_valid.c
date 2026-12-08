/* SCHEMAS x VALID: a document that is checked against both a DTD and an XML Schema.
 * The DTD can add default attributes (XML_PARSE_DTDATTR) that the schema requires. */
#include "gen_common.h"
#ifdef LIBXML_SCHEMAS_ENABLED
#include <libxml/xmlschemas.h>
#endif

int main(void) {
#if defined(LIBXML_SCHEMAS_ENABLED) && defined(LIBXML_VALID_ENABLED)
    gen_quiet();
    static const char xsd[] =
    "<xs:schema xmlns:xs='http://www.w3.org/2001/XMLSchema'>"
    " <xs:element name='cfg'><xs:complexType>"
    "  <xs:attribute name='mode' use='required'><xs:simpleType><xs:restriction base='xs:string'>"
    "   <xs:enumeration value='fast'/><xs:enumeration value='safe'/></xs:restriction></xs:simpleType></xs:attribute>"
    " </xs:complexType></xs:element></xs:schema>";
    static const char doc[] =
    "<!DOCTYPE cfg [<!ELEMENT cfg EMPTY><!ATTLIST cfg mode (fast|safe) 'safe'>]><cfg/>";
    static const char wrong[] =
    "<!DOCTYPE cfg [<!ELEMENT cfg EMPTY><!ATTLIST cfg mode CDATA 'slow'>]><cfg/>";
    xmlSchemaParserCtxtPtr pc = xmlSchemaNewMemParserCtxt(xsd, sizeof(xsd) - 1);
    xmlSchemaPtr s = xmlSchemaParse(pc); xmlSchemaFreeParserCtxt(pc);
    xmlSchemaValidCtxtPtr v = xmlSchemaNewValidCtxt(s);

    /* parser.h XML_PARSE_DTDATTR: "default DTD attributes" are added to the tree. */
    xmlDocPtr plain = xmlReadMemory(doc, sizeof(doc) - 1, "a.xml", NULL, 0);
    xmlDocPtr dflt = xmlReadMemory(doc, sizeof(doc) - 1, "b.xml", NULL, XML_PARSE_DTDATTR);
    xmlDocPtr vonly = xmlReadMemory(doc, sizeof(doc) - 1, "c.xml", NULL, XML_PARSE_DTDVALID);
    xmlDocPtr both = xmlReadMemory(doc, sizeof(doc) - 1, "e.xml", NULL, XML_PARSE_DTDVALID | XML_PARSE_DTDATTR);
    xmlDocPtr bad = xmlReadMemory(wrong, sizeof(wrong) - 1, "d.xml", NULL, XML_PARSE_DTDATTR);
    CHECK("schemas_valid-1.0 setup", s && v && plain && dflt && vonly && both && bad);
    CHECK("schemas_valid-1.1 without DTD defaults the required attribute is missing", xmlSchemaValidateDoc(v, plain) > 0);
    CHECK("schemas_valid-1.2 DTD default satisfies the schema", xmlSchemaValidateDoc(v, dflt) == 0);
    /* Revised in round 1: the first version expected DTDVALID alone to add the default.
     * It does not: SAX2.c adds defaulted attributes to the tree only with XML_COMPLETE_ATTRS,
     * i.e. XML_PARSE_DTDATTR. DTD validation passes, the schema then sees no attribute. */
    CHECK("schemas_valid-1.3 DTDVALID alone does not add the default", xmlSchemaValidateDoc(v, vonly) > 0);
    CHECK("schemas_valid-1.6 DTDVALID|DTDATTR satisfies the schema", xmlSchemaValidateDoc(v, both) == 0);
    CHECK("schemas_valid-1.4 DTD-valid default rejected by schema enum", xmlSchemaValidateDoc(v, bad) > 0);
    xmlValidCtxtPtr vc = xmlNewValidCtxt(); vc->error = NULL; vc->warning = NULL;
    CHECK("schemas_valid-1.5 same document is DTD-valid", xmlValidateDocument(vc, bad) == 1);
    xmlFreeValidCtxt(vc);
    xmlFreeDoc(plain); xmlFreeDoc(dflt); xmlFreeDoc(vonly); xmlFreeDoc(both); xmlFreeDoc(bad);
    xmlSchemaFreeValidCtxt(v); xmlSchemaFree(s);
#else
    GEN_SKIP("schemas_valid-*", "needs SCHEMAS and VALID");
#endif
    GEN_DONE("gen_schemas_valid");
}
