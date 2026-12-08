/* Coverage round: xmlschemastypes.c (64%) and xmlschemas.c (66%).
 * Oracle: XML Schema Part 2: Datatypes (W3C, 2004): lexical spaces, value
 * ranges, facets, and the order relation of dates/durations (3.2.6, 3.2.7). */
#include "gen_common.h"
#ifdef LIBXML_SCHEMAS_ENABLED
#include <libxml/xmlschemas.h>
#include <libxml/xmlschemastypes.h>

static void lex(const char *type, const char *value, int valid) {
    xmlSchemaTypePtr t = xmlSchemaGetPredefinedType(BAD_CAST type, BAD_CAST "http://www.w3.org/2001/XMLSchema");
    xmlSchemaValPtr v = NULL;
    int rc = t ? xmlSchemaValidatePredefinedType(t, BAD_CAST value, &v) : -99;
    char name[200];
    snprintf(name, sizeof(name), "%s '%s' is %s", type, value, valid ? "valid" : "invalid");
    CHECK(name, valid ? rc == 0 : rc > 0);
    if (v) xmlSchemaFreeValue(v);
}
static xmlSchemaValPtr val(const char *type, const char *value) {
    xmlSchemaTypePtr t = xmlSchemaGetPredefinedType(BAD_CAST type, BAD_CAST "http://www.w3.org/2001/XMLSchema");
    xmlSchemaValPtr v = NULL;
    xmlSchemaValPredefTypeNode(t, BAD_CAST value, &v, NULL);
    return v;
}
static int cmp(const char *type, const char *a, const char *b) {
    xmlSchemaValPtr x = val(type, a), y = val(type, b);
    int r = (x && y) ? xmlSchemaCompareValues(x, y) : -3;
    xmlSchemaFreeValue(x); xmlSchemaFreeValue(y);
    return r;
}
static int canon_is(const char *type, const char *value, const char *want) {
    xmlSchemaValPtr v = val(type, value);
    const xmlChar *c = NULL;
    int r = v && xmlSchemaGetCanonValue(v, &c) == 0 && c && strcmp((char *) c, want) == 0;
    if (!r) printf("     canon of %s '%s' = '%s'\n", type, value, c ? (char *) c : "(null)");
    xmlFree((xmlChar *) c); xmlSchemaFreeValue(v);
    return r;
}
#endif

int main(void) {
#ifdef LIBXML_SCHEMAS_ENABLED
    gen_quiet();
    xmlSchemaInitTypes();
    /* lexical spaces and ranges */
    lex("boolean", "true", 1); lex("boolean", "0", 1); lex("boolean", "yes", 0);
    lex("decimal", "-1.23", 1); lex("decimal", "+.5", 1); lex("decimal", "1e3", 0);
    lex("integer", "0012", 1); lex("integer", "1.0", 0);
    lex("byte", "127", 1); lex("byte", "128", 0); lex("unsignedByte", "255", 1); lex("unsignedByte", "-1", 0);
    lex("short", "-32768", 1); lex("short", "32768", 0);
    lex("int", "2147483647", 1); lex("int", "2147483648", 0);
    lex("long", "-9223372036854775808", 1); lex("long", "9223372036854775808", 0);
    lex("unsignedLong", "18446744073709551615", 1); lex("unsignedLong", "18446744073709551616", 0);
    lex("nonNegativeInteger", "0", 1); lex("positiveInteger", "0", 0); lex("negativeInteger", "-1", 1);
    lex("nonPositiveInteger", "1", 0);
    lex("double", "INF", 1); lex("double", "-INF", 1); lex("double", "NaN", 1); lex("double", "1.5E-3", 1);
    lex("double", "inf", 0); lex("float", "3.4e38", 1);
    lex("date", "2026-12-08", 1); lex("date", "2026-02-30", 0); lex("date", "2024-02-29", 1); lex("date", "2023-02-29", 0);
    lex("date", "-0044-03-15", 1); lex("date", "2026-12-08Z", 1); lex("date", "2026-12-08+14:00", 1); lex("date", "2026-12-08+15:00", 0);
    lex("dateTime", "2026-12-08T09:30:00.123+03:00", 1); lex("dateTime", "2026-12-08T24:00:00", 1);
    lex("dateTime", "2026-12-08T25:00:00", 0); lex("dateTime", "2026-12-08 09:30:00", 0);
    lex("time", "23:59:59.999", 1); lex("time", "23:60:00", 0);
    lex("gYear", "2026", 1); lex("gYearMonth", "2026-13", 0); lex("gMonthDay", "--02-29", 1);
    lex("gDay", "---31", 1); lex("gMonth", "--12", 1); lex("gMonth", "--13", 0);
    lex("duration", "P1Y2M3DT4H5M6.7S", 1); lex("duration", "-PT1S", 1); lex("duration", "P", 0); lex("duration", "P1DT", 0);
    lex("hexBinary", "0aFF", 1); lex("hexBinary", "0aF", 0);
    lex("base64Binary", "SGVsbG8=", 1); lex("base64Binary", "SGVsbG8", 0);
    lex("anyURI", "http://example.com/a b", 1);
    lex("language", "en-GB", 1); lex("language", "toolonglanguage", 0);
    lex("NCName", "a.b-c", 1); lex("NCName", "a:b", 0); lex("Name", "a:b", 1);
    lex("NMTOKEN", "-x", 1); lex("NMTOKENS", "a b c", 1); lex("NMTOKENS", "", 0);
    lex("token", "a b", 1); lex("normalizedString", "a\tb", 1);
    lex("ID", "x1", 1); lex("IDREFS", "a b", 1);
    /* Revised in round 1: was expected valid. Part 2, 3.3.11: an ENTITY value must name an
     * unparsed entity declared in the DTD; without a document there is none. */
    lex("ENTITY", "e", 0);
    lex("QName", "xs:int", 1);

    /* order relation */
    CHECK("cmp-1 decimal 1.50 = 1.5", cmp("decimal", "1.50", "1.5") == 0);
    CHECK("cmp-2 decimal -2 < 1", cmp("decimal", "-2", "1") == -1);
    CHECK("cmp-3 integer big", cmp("integer", "123456789012345678901234567890", "123456789012345678901234567891") == -1);
    CHECK("cmp-4 dateTime with time zones equal", cmp("dateTime", "2026-12-08T12:00:00Z", "2026-12-08T15:00:00+03:00") == 0);
    CHECK("cmp-5 dateTime order", cmp("dateTime", "2026-12-08T12:00:00Z", "2026-12-08T12:00:01Z") == -1);
    CHECK("cmp-6 date order", cmp("date", "2026-01-01", "2025-12-31") == 1);
    CHECK("cmp-7 duration P1D < P2D", cmp("duration", "P1D", "P2D") == -1);
    CHECK("cmp-8 duration P1M vs P30D indeterminate", cmp("duration", "P1M", "P30D") == 2);
    CHECK("cmp-9 duration PT24H = P1D", cmp("duration", "PT24H", "P1D") == 0);
    CHECK("cmp-10 string order", cmp("string", "abc", "abd") != 0);
    CHECK("cmp-11 time order", cmp("time", "10:00:00", "09:59:59") == 1);
    CHECK("cmp-12 boolean equal", cmp("boolean", "1", "true") == 0);

    /* canonical values (Part 2: canonical representations) */
    CHECK("canon-1 decimal", canon_is("decimal", "+001.500", "1.5"));
    CHECK("canon-2 integer", canon_is("integer", "+007", "7"));
    CHECK("canon-3 boolean", canon_is("boolean", "1", "true"));
    CHECK("canon-4 dateTime to UTC", canon_is("dateTime", "2026-12-08T12:00:00+03:00", "2026-12-08T09:00:00Z"));
    CHECK("canon-5 hexBinary upper case", canon_is("hexBinary", "0aff", "0AFF"));

    /* facets through a schema */
    static const char xsd[] =
    "<xs:schema xmlns:xs='http://www.w3.org/2001/XMLSchema'>"
    "<xs:simpleType name='code'><xs:restriction base='xs:string'><xs:pattern value='[A-Z]{3}-\\d+'/>"
    "  <xs:maxLength value='8'/></xs:restriction></xs:simpleType>"
    "<xs:simpleType name='money'><xs:restriction base='xs:decimal'><xs:totalDigits value='5'/>"
    "  <xs:fractionDigits value='2'/><xs:minInclusive value='0'/><xs:maxExclusive value='1000'/></xs:restriction></xs:simpleType>"
    "<xs:simpleType name='color'><xs:restriction base='xs:token'><xs:enumeration value='red'/><xs:enumeration value='green'/></xs:restriction></xs:simpleType>"
    "<xs:simpleType name='colors'><xs:list itemType='color'/></xs:simpleType>"
    "<xs:simpleType name='num-or-color'><xs:union memberTypes='xs:int color'/></xs:simpleType>"
    "<xs:simpleType name='len3'><xs:restriction base='xs:hexBinary'><xs:length value='3'/></xs:restriction></xs:simpleType>"
    "<xs:simpleType name='ws'><xs:restriction base='xs:string'><xs:whiteSpace value='collapse'/><xs:minLength value='3'/></xs:restriction></xs:simpleType>"
    "<xs:element name='r'><xs:complexType><xs:sequence>"
    "  <xs:element name='c' type='code' minOccurs='0'/><xs:element name='m' type='money' minOccurs='0'/>"
    "  <xs:element name='k' type='colors' minOccurs='0'/><xs:element name='u' type='num-or-color' minOccurs='0'/>"
    "  <xs:element name='h' type='len3' minOccurs='0'/><xs:element name='w' type='ws' minOccurs='0'/>"
    "  <xs:choice minOccurs='0'><xs:element name='x1' type='xs:date'/><xs:element name='x2' type='xs:duration'/></xs:choice>"
    "  <xs:any namespace='##other' processContents='lax' minOccurs='0'/>"
    "</xs:sequence><xs:attribute name='v' type='xs:gYear' default='2026'/><xs:anyAttribute processContents='skip'/></xs:complexType></xs:element>"
    "</xs:schema>";
    xmlSchemaParserCtxtPtr pc = xmlSchemaNewMemParserCtxt(xsd, sizeof(xsd) - 1);
    xmlSchemaPtr s = xmlSchemaParse(pc); xmlSchemaFreeParserCtxt(pc);
    CHECK("facets-0 schema compiles", s != NULL);
    struct { const char *doc; int valid; } cases[] = {
        {"<r><c>ABC-12</c></r>", 1}, {"<r><c>abc-12</c></r>", 0}, {"<r><c>ABC-12345</c></r>", 0},
        {"<r><m>999.99</m></r>", 1}, {"<r><m>1000</m></r>", 0}, {"<r><m>1.234</m></r>", 0}, {"<r><m>-1</m></r>", 0},
        {"<r><k>red green  red</k></r>", 1}, {"<r><k>red blue</k></r>", 0},
        {"<r><u>42</u></r>", 1}, {"<r><u>green</u></r>", 1}, {"<r><u>4.2</u></r>", 0},
        {"<r><h>0a0b0c</h></r>", 1}, {"<r><h>0a0b</h></r>", 0},
        {"<r><w>  a   b  </w></r>", 1}, {"<r><w>  a  </w></r>", 0},
        {"<r><x1>2026-12-08</x1></r>", 1}, {"<r><x2>P1D</x2></r>", 1}, {"<r><x1>2026-12-08</x1><x2>P1D</x2></r>", 0},
        {"<r><o:any xmlns:o='urn:o'/></r>", 1}, {"<r><any/></r>", 0},
        {"<r v='1999' extra='ok'/>", 1}, {"<r v='99'/>", 0},
        {"<r><m>5</m><c>ABC-1</c></r>", 0},
    };
    xmlSchemaValidCtxtPtr vc = xmlSchemaNewValidCtxt(s);
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        xmlDocPtr d = xmlReadMemory(cases[i].doc, (int) strlen(cases[i].doc), "f.xml", NULL, 0);
        int rc = xmlSchemaValidateDoc(vc, d);
        char name[200];
        snprintf(name, sizeof(name), "facets-%u %s is %s", i + 1, cases[i].doc, cases[i].valid ? "valid" : "invalid");
        CHECK(name, cases[i].valid ? rc == 0 : rc > 0);
        xmlFreeDoc(d);
    }
    /* default attribute inserted by validation (XSD Part 1, 3.4.4 attribute defaults) */
    xmlDocPtr d = xmlReadMemory("<r/>", 4, "d.xml", NULL, 0);
    xmlSchemaSetValidOptions(vc, XML_SCHEMA_VAL_VC_I_CREATE);
    xmlSchemaValidateDoc(vc, d);
    xmlChar *v = xmlGetProp(xmlDocGetRootElement(d), BAD_CAST "v");
    CHECK("facets-default attribute created", v && strcmp((char *) v, "2026") == 0);
    xmlFree(v); xmlFreeDoc(d);
    xmlSchemaFreeValidCtxt(vc); xmlSchemaFree(s);

    /* schema errors: a broken schema is rejected */
    static const char badxsd[] =
    "<xs:schema xmlns:xs='http://www.w3.org/2001/XMLSchema'><xs:element name='e' type='nosuch'/>"
    "<xs:simpleType name='t'><xs:restriction base='xs:int'><xs:maxLength value='2'/></xs:restriction></xs:simpleType></xs:schema>";
    pc = xmlSchemaNewMemParserCtxt(badxsd, sizeof(badxsd) - 1);
    s = xmlSchemaParse(pc); xmlSchemaFreeParserCtxt(pc);
    CHECK("schema-err unknown type / bad facet rejected", s == NULL);
    xmlSchemaFree(s);
#else
    GEN_SKIP("cov_schematypes-*", "needs SCHEMAS");
#endif
    GEN_DONE("gen_cov_schematypes");
}
