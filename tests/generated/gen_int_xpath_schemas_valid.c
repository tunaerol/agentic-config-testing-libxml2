/* Round 3, 3-way interaction: XPATH x SCHEMAS x VALID.
 *
 * IDs can come from three places: a DTD (attribute type ID), an XML Schema
 * (type xs:ID, registered during validation) and Relax NG with the XSD
 * datatype library. XPath's id() function must find all of them, and the
 * schema languages must enforce ID uniqueness and IDREF targets.
 *
 * Oracle: XPath 1.0 section 4.1 (id()), XML Schema Part 2 3.3.8/3.3.9
 * (ID unique, IDREF must match an ID), Relax NG DTD compatibility is not
 * used (XSD datatypes only), xmlschemas.h / relaxng.h return values.
 */
#include "gen_common.h"
#ifdef LIBXML_XPATH_ENABLED
#include <libxml/xpath.h>
#endif
#ifdef LIBXML_SCHEMAS_ENABLED
#include <libxml/xmlschemas.h>
#include <libxml/relaxng.h>
#endif
#ifdef LIBXML_RELAXNG_ENABLED
#include <libxml/relaxng.h>
#endif

#ifdef LIBXML_XPATH_ENABLED
/* Value of @name of the first node selected by expr, or NULL. */
static xmlChar *first_name(xmlDocPtr d, const char *expr) {
    xmlXPathContextPtr c = xmlXPathNewContext(d);
    xmlXPathObjectPtr o = xmlXPathEvalExpression(BAD_CAST expr, c);
    xmlChar *r = NULL;
    if (o && o->type == XPATH_NODESET && o->nodesetval && o->nodesetval->nodeNr > 0)
        r = xmlGetProp(o->nodesetval->nodeTab[0], BAD_CAST "name");
    xmlXPathFreeObject(o);
    xmlXPathFreeContext(c);
    return r;
}
static double num(xmlDocPtr d, const char *expr) {
    xmlXPathContextPtr c = xmlXPathNewContext(d);
    xmlXPathObjectPtr o = xmlXPathEvalExpression(BAD_CAST expr, c);
    double v = o ? xmlXPathCastToNumber(o) : -1;
    xmlXPathFreeObject(o);
    xmlXPathFreeContext(c);
    return v;
}
#endif

static const char *XSD =
    "<xs:schema xmlns:xs='http://www.w3.org/2001/XMLSchema'>"
    " <xs:element name='r'><xs:complexType><xs:sequence>"
    "  <xs:element name='p' maxOccurs='unbounded'><xs:complexType>"
    "   <xs:attribute name='key' type='xs:ID'/>"
    "   <xs:attribute name='ref' type='xs:IDREF'/>"
    "   <xs:attribute name='name' type='xs:string'/>"
    "  </xs:complexType></xs:element>"
    " </xs:sequence></xs:complexType></xs:element>"
    "</xs:schema>";

static const char *RNG =
    "<element name='r' xmlns='http://relaxng.org/ns/structure/1.0'"
    " datatypeLibrary='http://www.w3.org/2001/XMLSchema-datatypes'>"
    " <oneOrMore><element name='p'>"
    "  <attribute name='key'><data type='ID'/></attribute>"
    "  <optional><attribute name='ref'><data type='IDREF'/></attribute></optional>"
    "  <attribute name='name'><text/></attribute>"
    " </element></oneOrMore>"
    "</element>";

int main(void) {
    xmlDocPtr d;
    gen_quiet();
    const char *dtd_doc =
        "<!DOCTYPE r [<!ATTLIST p key ID #IMPLIED>]>"
        "<r><p key='k1' name='one'/><p key='k2' name='two'/></r>";
    const char *plain_ok = "<r><p key='k1' name='one'/><p key='k2' ref='k1' name='two'/></r>";
    const char *plain_dup = "<r><p key='k1' name='one'/><p key='k1' name='two'/></r>";
    const char *plain_dangling = "<r><p key='k1' name='one'/><p key='k2' ref='zz' name='two'/></r>";

#ifdef LIBXML_XPATH_ENABLED
    /* XPATH x DTD IDs: needs no DTD validation (IDs are registered while parsing). */
    d = xmlReadMemory(dtd_doc, (int) strlen(dtd_doc), "d.xml", NULL, 0);
    xmlChar *n = d ? first_name(d, "id('k2')") : NULL;
    CHECK("xsv-1.0 id() finds an ID declared in the internal DTD", n && xmlStrEqual(n, BAD_CAST "two"));
    xmlFree(n);
    CHECK("xsv-1.1 id('k1 k2 k9') selects the two existing elements", d && num(d, "count(id('k1 k2 k9'))") == 2);
    xmlFreeDoc(d);
    /* Without a DTD or schema, 'key' is not an ID. */
    d = xmlReadMemory(plain_ok, (int) strlen(plain_ok), "p.xml", NULL, 0);
    CHECK("xsv-1.2 id() finds nothing before any schema assigned ID types", d && num(d, "count(id('k1'))") == 0);
    xmlFreeDoc(d);
#else
    GEN_SKIP("xsv-1.*", "needs XPATH");
#endif

#ifdef LIBXML_SCHEMAS_ENABLED
    xmlSchemaParserCtxtPtr pc = xmlSchemaNewMemParserCtxt(XSD, (int) strlen(XSD));
    xmlSchemaPtr s = xmlSchemaParse(pc);
    xmlSchemaFreeParserCtxt(pc);
    CHECK("xsv-2.0 schema with xs:ID / xs:IDREF compiles", s != NULL);
    if (s) {
        xmlSchemaValidCtxtPtr vc = xmlSchemaNewValidCtxt(s);
        xmlSchemaSetValidStructuredErrors(vc, gen_silence_s, NULL);
        d = xmlReadMemory(plain_ok, (int) strlen(plain_ok), "p.xml", NULL, 0);
        CHECK("xsv-2.1 XSD: unique IDs and matching IDREF are valid", xmlSchemaValidateDoc(vc, d) == 0);
        /* Schema validation registers xs:ID values as document IDs. */
        CHECK("xsv-2.2 after XSD validation xmlGetID finds k2", xmlGetID(d, BAD_CAST "k2") != NULL);
#ifdef LIBXML_XPATH_ENABLED
        xmlChar *nn = first_name(d, "id('k2')");
        CHECK("xsv-2.3 after XSD validation XPath id() finds k2 (XPATH x SCHEMAS)",
              nn && xmlStrEqual(nn, BAD_CAST "two"));
        xmlFree(nn);
        CHECK("xsv-2.4 id(//p[2]/@ref) follows the IDREF to the first p", d && num(d, "count(id(//p[2]/@ref)[@name='one'])") == 1);
#else
        GEN_SKIP("xsv-2.3/2.4", "needs XPATH");
#endif
        xmlFreeDoc(d);
        d = xmlReadMemory(plain_dup, (int) strlen(plain_dup), "p.xml", NULL, 0);
        CHECK("xsv-2.5 XSD: duplicate xs:ID is invalid", xmlSchemaValidateDoc(vc, d) > 0);
        xmlFreeDoc(d);
        d = xmlReadMemory(plain_dangling, (int) strlen(plain_dangling), "p.xml", NULL, 0);
        /* CHARACTERIZATION: XML Schema 1.0 (Validation Root Valid (ID/IDREF)) makes a
         * dangling IDREF invalid, but libxml2 does not implement that rule
         * ("VAL TODO" in xmlschemas.c, xmlSchemaValidatorPopElem). Known gap, so the
         * check records the observed behaviour: accepted. */
        CHECK("xsv-2.6 XSD: dangling IDREF accepted (documented TODO, characterization)",
              xmlSchemaValidateDoc(vc, d) == 0);
        xmlFreeDoc(d);
        xmlSchemaFreeValidCtxt(vc);
        xmlSchemaFree(s);
    }
#else
    GEN_SKIP("xsv-2.*", "needs SCHEMAS");
#endif

#ifdef LIBXML_RELAXNG_ENABLED
    xmlRelaxNGParserCtxtPtr rp = xmlRelaxNGNewMemParserCtxt(RNG, (int) strlen(RNG));
    xmlRelaxNGPtr g = xmlRelaxNGParse(rp);
    xmlRelaxNGFreeParserCtxt(rp);
    CHECK("xsv-3.0 Relax NG grammar with XSD ID/IDREF compiles", g != NULL);
    if (g) {
        xmlRelaxNGValidCtxtPtr rv = xmlRelaxNGNewValidCtxt(g);
        xmlRelaxNGSetValidStructuredErrors(rv, gen_silence_s, NULL);
        d = xmlReadMemory(plain_ok, (int) strlen(plain_ok), "p.xml", NULL, 0);
        CHECK("xsv-3.1 RNG: unique IDs and matching IDREF are valid", xmlRelaxNGValidateDoc(rv, d) == 0);
        xmlFreeDoc(d);
        /* Duplicate IDs and dangling IDREFs: both are errors for an ID/IDREF
         * datatype (XSD Part 2 3.3.8, 3.3.9). In libxml2 both checks live in
         * valid.c (xmlAddID duplicate check, xmlValidateDocumentFinal). */
        d = xmlReadMemory(plain_dup, (int) strlen(plain_dup), "p.xml", NULL, 0);
        CHECK("xsv-3.2 RNG: duplicate ID is invalid", xmlRelaxNGValidateDoc(rv, d) != 0);
        xmlFreeDoc(d);
        d = xmlReadMemory(plain_dangling, (int) strlen(plain_dangling), "p.xml", NULL, 0);
        CHECK("xsv-3.3 RNG: dangling IDREF is invalid (needs VALID inside libxml2, finding 3)",
              xmlRelaxNGValidateDoc(rv, d) != 0);
        xmlFreeDoc(d);
        xmlRelaxNGFreeValidCtxt(rv);
        xmlRelaxNGFree(g);
    }
#else
    GEN_SKIP("xsv-3.*", "needs RELAXNG (SCHEMAS)");
#endif
    GEN_DONE("gen_int_xpath_schemas_valid");
}
