/* XPATH x SCHEMAS: identity constraints (xs:key/xs:unique use an XPath subset) and
 * ID registration by schema validation, read back with the XPath id() function. */
#include "gen_common.h"
#ifdef LIBXML_SCHEMAS_ENABLED
#include <libxml/xmlschemas.h>
#endif
#ifdef LIBXML_XPATH_ENABLED
#include <libxml/xpath.h>
#endif

#ifdef LIBXML_SCHEMAS_ENABLED
static const char xsd[] =
"<xs:schema xmlns:xs='http://www.w3.org/2001/XMLSchema'>"
" <xs:element name='list'><xs:complexType><xs:sequence>"
"  <xs:element name='item' maxOccurs='unbounded'><xs:complexType>"
"   <xs:attribute name='key' type='xs:ID' use='required'/>"
"   <xs:attribute name='n' type='xs:int'/>"
"  </xs:complexType></xs:element>"
" </xs:sequence></xs:complexType>"
" <xs:unique name='uniqN'><xs:selector xpath='item'/><xs:field xpath='@n'/></xs:unique>"
" </xs:element></xs:schema>";

static int validate(xmlSchemaPtr s, xmlDocPtr d) {
    xmlSchemaValidCtxtPtr v = xmlSchemaNewValidCtxt(s);
    int r = xmlSchemaValidateDoc(v, d);
    xmlSchemaFreeValidCtxt(v);
    return r;
}
#endif

int main(void) {
#ifdef LIBXML_SCHEMAS_ENABLED
    gen_quiet();
    xmlSchemaParserCtxtPtr pc = xmlSchemaNewMemParserCtxt(xsd, sizeof(xsd) - 1);
    xmlSchemaPtr schema = xmlSchemaParse(pc);
    xmlSchemaFreeParserCtxt(pc);
    CHECK("xpath_schemas-1.0 schema with xs:unique compiles", schema != NULL);

    static const char ok[] = "<list><item key='a' n='1'/><item key='b' n='2'/></list>";
    static const char dup[] = "<list><item key='a' n='1'/><item key='b' n='1'/></list>";
    xmlDocPtr d1 = xmlReadMemory(ok, sizeof(ok) - 1, "ok.xml", NULL, 0);
    xmlDocPtr d2 = xmlReadMemory(dup, sizeof(dup) - 1, "dup.xml", NULL, 0);
    /* XSD 1.0 3.11.4: a duplicate xs:unique field value makes the instance invalid. */
    CHECK("xpath_schemas-1.1 unique values valid", validate(schema, d1) == 0);
    CHECK("xpath_schemas-1.2 duplicate xs:unique value invalid", validate(schema, d2) > 0);

#ifdef LIBXML_XPATH_ENABLED
    /* CHARACTERIZATION: xs:ID attributes are registered as IDs during validation,
     * so XPath id() finds the element only after xmlSchemaValidateDoc. */
    xmlDocPtr d3 = xmlReadMemory(ok, sizeof(ok) - 1, "ok.xml", NULL, 0);
    xmlXPathContextPtr c = xmlXPathNewContext(d3);
    xmlXPathObjectPtr o = xmlXPathEvalExpression(BAD_CAST "count(id('b'))", c);
    double before = xmlXPathCastToNumber(o); xmlXPathFreeObject(o);
    validate(schema, d3);
    o = xmlXPathEvalExpression(BAD_CAST "string(id('b')/@n)", c);
    xmlChar *after = xmlXPathCastToString(o); xmlXPathFreeObject(o);
    CHECK("xpath_schemas-2.1 no ID before validation", before == 0);
    CHECK("xpath_schemas-2.2 id() finds xs:ID after validation", after && strcmp((char *) after, "2") == 0);
    xmlFree(after); xmlXPathFreeContext(c); xmlFreeDoc(d3);
#else
    GEN_SKIP("xpath_schemas-2.*", "needs XPATH");
#endif
    xmlFreeDoc(d1); xmlFreeDoc(d2); xmlSchemaFree(schema);
#else
    GEN_SKIP("xpath_schemas-*", "needs SCHEMAS");
#endif
    GEN_DONE("gen_xpath_schemas");
}
