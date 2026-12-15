/* Round 3, 3-way interaction through the streaming reader: VALID x SCHEMAS x XPATH.
 *
 * xmlreader.c has its own validation hooks for DTD (VALID), XML Schema and
 * Relax NG (SCHEMAS), and xmlTextReaderExpand gives a subtree on which XPath
 * can run. This test drives all three validators through the reader and
 * then queries an expanded subtree with XPath.
 *
 * Oracle: xmlreader.h (xmlTextReaderIsValid: "1 if valid, 0 if no, -1 in
 * case of error"; XML_PARSER_VALIDATE; xmlTextReaderSchemaValidate /
 * RelaxNGValidate return 0 on success), parser.h, XPath 1.0.
 */
#include "gen_common.h"
#ifdef LIBXML_READER_ENABLED
#include <libxml/xmlreader.h>
#endif
#ifdef LIBXML_XPATH_ENABLED
#include <libxml/xpath.h>
#endif

#ifdef LIBXML_READER_ENABLED
static const char *DTD_OK =
    "<!DOCTYPE r [<!ELEMENT r (i+)><!ELEMENT i (#PCDATA)><!ATTLIST i n CDATA #REQUIRED>]>"
    "<r><i n='1'>a</i><i n='2'>b</i></r>";
static const char *DTD_BAD =
    "<!DOCTYPE r [<!ELEMENT r (i+)><!ELEMENT i (#PCDATA)><!ATTLIST i n CDATA #REQUIRED>]>"
    "<r><i>a</i><j/></r>";
static const char *PLAIN_OK = "<r><i n='1'>a</i><i n='2'>b</i></r>";
static const char *PLAIN_BAD = "<r><i>a</i><j/></r>";
static const char *XSD =
    "<xs:schema xmlns:xs='http://www.w3.org/2001/XMLSchema'>"
    "<xs:element name='r'><xs:complexType><xs:sequence>"
    "<xs:element name='i' maxOccurs='unbounded'><xs:complexType><xs:simpleContent>"
    "<xs:extension base='xs:string'><xs:attribute name='n' type='xs:int' use='required'/>"
    "</xs:extension></xs:simpleContent></xs:complexType></xs:element>"
    "</xs:sequence></xs:complexType></xs:element></xs:schema>";
static const char *RNG =
    "<element name='r' xmlns='http://relaxng.org/ns/structure/1.0'><oneOrMore>"
    "<element name='i'><attribute name='n'/><text/></element></oneOrMore></element>";

/* Read to the end; returns -1 on a reader error, else the validity flag. */
static int drain(xmlTextReaderPtr r) {
    int ret;
    while ((ret = xmlTextReaderRead(r)) == 1) {}
    if (ret < 0) return -1;
    return xmlTextReaderIsValid(r);
}

static void quiet_reader(xmlTextReaderPtr r) {
    xmlTextReaderSetStructuredErrorHandler(r, gen_silence_s, NULL);
}
#endif

int main(void) {
    gen_quiet();
#ifdef LIBXML_READER_ENABLED
    xmlTextReaderPtr r;

    /* 1.x DTD validation through the reader */
    r = xmlReaderForMemory(DTD_OK, (int) strlen(DTD_OK), "ok.xml", NULL, XML_PARSE_DTDVALID);
    quiet_reader(r);
    int v_ok = drain(r);
    xmlFreeTextReader(r);
    r = xmlReaderForMemory(DTD_BAD, (int) strlen(DTD_BAD), "bad.xml", NULL, XML_PARSE_DTDVALID);
    quiet_reader(r);
    int v_bad = drain(r);
    xmlFreeTextReader(r);
#ifdef LIBXML_VALID_ENABLED
    CHECK("rvs-1.0 reader DTD validation: valid doc -> 1", v_ok == 1);
    CHECK("rvs-1.1 reader DTD validation: invalid doc -> 0", v_bad == 0);
#else
    /* Without VALID the caller cannot tell; the flag must at least not claim validity
     * of a document that was never validated (same expectation as gen_int_valid_off). */
    (void) v_ok;
    GEN_SKIP("rvs-1.0", "needs VALID");
    CHECK("rvs-1.1 reader without VALID: invalid doc not reported valid", v_bad != 1);
#endif
    /* XML_PARSER_VALIDATE property mirrors the option */
    r = xmlReaderForMemory(DTD_OK, (int) strlen(DTD_OK), "ok.xml", NULL, XML_PARSE_DTDVALID);
    CHECK("rvs-1.2 XML_PARSER_VALIDATE property is set by XML_PARSE_DTDVALID",
          xmlTextReaderGetParserProp(r, XML_PARSER_VALIDATE) == 1);
    xmlFreeTextReader(r);

#ifdef LIBXML_SCHEMAS_ENABLED
    /* 2.x XML Schema through the reader */
    xmlSchemaParserCtxtPtr spc = xmlSchemaNewMemParserCtxt(XSD, (int) strlen(XSD));
    xmlSchemaPtr schema = xmlSchemaParse(spc);
    xmlSchemaFreeParserCtxt(spc);
    r = xmlReaderForMemory(PLAIN_OK, (int) strlen(PLAIN_OK), "ok.xml", NULL, 0);
    quiet_reader(r);
    CHECK("rvs-2.0 xmlTextReaderSetSchema before reading", xmlTextReaderSetSchema(r, schema) == 0);
    CHECK("rvs-2.1 XSD via reader: valid doc -> 1", drain(r) == 1);
    xmlFreeTextReader(r);
    r = xmlReaderForMemory(PLAIN_BAD, (int) strlen(PLAIN_BAD), "bad.xml", NULL, 0);
    quiet_reader(r);
    xmlTextReaderSetSchema(r, schema);
    CHECK("rvs-2.2 XSD via reader: invalid doc -> 0", drain(r) == 0);
    xmlFreeTextReader(r);
    gen_write("rvs.xsd", XSD);
    r = xmlReaderForMemory(PLAIN_BAD, (int) strlen(PLAIN_BAD), "bad.xml", NULL, 0);
    quiet_reader(r);
    CHECK("rvs-2.3 xmlTextReaderSchemaValidate(file) accepted", xmlTextReaderSchemaValidate(r, "rvs.xsd") == 0);
    CHECK("rvs-2.4 ... and finds the invalid doc invalid", drain(r) == 0);
    xmlFreeTextReader(r);
    remove("rvs.xsd");
    xmlSchemaFree(schema);

    /* 2.5+ Relax NG through the reader */
    gen_write("rvs.rng", RNG);
    r = xmlReaderForMemory(PLAIN_OK, (int) strlen(PLAIN_OK), "ok.xml", NULL, 0);
    quiet_reader(r);
    CHECK("rvs-2.5 xmlTextReaderRelaxNGValidate(file) accepted", xmlTextReaderRelaxNGValidate(r, "rvs.rng") == 0);
    CHECK("rvs-2.6 RNG via reader: valid doc -> 1", drain(r) == 1);
    xmlFreeTextReader(r);
    r = xmlReaderForMemory(PLAIN_BAD, (int) strlen(PLAIN_BAD), "bad.xml", NULL, 0);
    quiet_reader(r);
    xmlTextReaderRelaxNGValidate(r, "rvs.rng");
    CHECK("rvs-2.7 RNG via reader: invalid doc -> 0", drain(r) == 0);
    xmlFreeTextReader(r);
    remove("rvs.rng");
    /* 2.8: DTD + XSD on one reader (VALID x SCHEMAS): the XSD result is reported */
    spc = xmlSchemaNewMemParserCtxt(XSD, (int) strlen(XSD));
    schema = xmlSchemaParse(spc);
    xmlSchemaFreeParserCtxt(spc);
    r = xmlReaderForMemory(DTD_OK, (int) strlen(DTD_OK), "ok.xml", NULL, XML_PARSE_DTDVALID);
    quiet_reader(r);
    xmlTextReaderSetSchema(r, schema);
    CHECK("rvs-2.8 DTD-valid and XSD-valid doc with both validators -> 1", drain(r) == 1);
    xmlFreeTextReader(r);
    xmlSchemaFree(schema);
#else
    GEN_SKIP("rvs-2.*", "needs SCHEMAS");
#endif

#ifdef LIBXML_XPATH_ENABLED
    /* 3.x expand a subtree while streaming and query it with XPath */
    r = xmlReaderForMemory(DTD_OK, (int) strlen(DTD_OK), "ok.xml", NULL, XML_PARSE_DTDATTR);
    int found = 0;
    double sum = -1;
    while (xmlTextReaderRead(r) == 1) {
        if (xmlTextReaderNodeType(r) == XML_READER_TYPE_ELEMENT &&
            xmlStrEqual(xmlTextReaderConstName(r), BAD_CAST "r")) {
            xmlNodePtr sub = xmlTextReaderExpand(r);
            if (sub) {
                found = 1;
                xmlXPathContextPtr c = xmlXPathNewContext(sub->doc);
                c->node = sub;
                xmlXPathObjectPtr o = xmlXPathEvalExpression(BAD_CAST "sum(i/@n)", c);
                sum = o ? xmlXPathCastToNumber(o) : -1;
                xmlXPathFreeObject(o);
                xmlXPathFreeContext(c);
            }
            break;
        }
    }
    xmlFreeTextReader(r);
    CHECK("rvs-3.0 xmlTextReaderExpand returns the subtree", found);
    CHECK("rvs-3.1 XPath over the expanded subtree: sum(i/@n) = 3", sum == 3);
#else
    GEN_SKIP("rvs-3.*", "needs XPATH");
#endif
#else
    GEN_SKIP("rvs-*", "needs READER");
#endif
    GEN_DONE("gen_int_reader_valid_schemas");
}
