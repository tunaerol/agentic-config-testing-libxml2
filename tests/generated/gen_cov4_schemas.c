/* Round 4, coverage-directed: XML Schema structures (xmlschemas.c, 3,758 uncovered lines).
 *
 * Gap: facet derivation checks (xmlSchemaDeriveAndValidateFacets 186,
 * xmlSchemaCheckCOSSTRestricts 99), identity constraints (key/keyref/unique:
 * xmlSchemaXPathProcessHistory 82, xmlSchemaBubbleIDCNodeTables 63),
 * redefine/include/import (xmlSchemaCheckSRCRedefineFirst 56, AddSchemaDoc 52,
 * FindRedefCompInGraph 42), notations (42), annotations (48), xsi:type, nil,
 * substitution groups, block/final, error messages (FormatItemForReport 87).
 *
 * Oracle: XML Schema 1.0 Part 1 (structures) and Part 2 (datatypes): a schema that
 * breaks a schema-component constraint must not compile; an instance that breaks
 * a validation rule must be reported invalid (xmlSchemaValidateDoc > 0).
 */
#include "gen_common.h"
#ifdef LIBXML_SCHEMAS_ENABLED
#include <libxml/xmlschemas.h>

#define XS "xmlns:xs='http://www.w3.org/2001/XMLSchema'"

static xmlSchemaPtr compile(const char *xsd) {
    xmlSchemaParserCtxtPtr pc = xmlSchemaNewMemParserCtxt(xsd, (int) strlen(xsd));
    xmlSchemaSetParserStructuredErrors(pc, gen_silence_s, NULL);
    xmlSchemaPtr s = xmlSchemaParse(pc);
    xmlSchemaFreeParserCtxt(pc);
    return s;
}
static int errs;
static void count(void *c, const xmlError *e) { (void) c; if (e) errs++; }
/* 0 valid, >0 invalid, <0 internal error, -9 instance not well-formed */
static int validate(xmlSchemaPtr s, const char *xml) {
    xmlDocPtr d = xmlReadMemory(xml, (int) strlen(xml), "i.xml", NULL, 0);
    if (!d) return -9;
    xmlSchemaValidCtxtPtr v = xmlSchemaNewValidCtxt(s);
    errs = 0;
    xmlSchemaSetValidStructuredErrors(v, count, NULL);
    int r = xmlSchemaValidateDoc(v, d);
    xmlSchemaFreeValidCtxt(v);
    xmlFreeDoc(d);
    return r;
}

/* schemas that break a constraint and must be rejected */
static const char *BADXSD[] = {
    /* facet restrictions that widen the base (cos-st-restricts / facet derivation) */
    "<xs:schema " XS "><xs:simpleType name='b'><xs:restriction base='xs:int'><xs:maxInclusive value='10'/></xs:restriction></xs:simpleType>"
    "<xs:simpleType name='d'><xs:restriction base='b'><xs:maxInclusive value='20'/></xs:restriction></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='b'><xs:restriction base='xs:string'><xs:maxLength value='5'/></xs:restriction></xs:simpleType>"
    "<xs:simpleType name='d'><xs:restriction base='b'><xs:maxLength value='6'/></xs:restriction></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='b'><xs:restriction base='xs:string'><xs:minLength value='3'/></xs:restriction></xs:simpleType>"
    "<xs:simpleType name='d'><xs:restriction base='b'><xs:minLength value='2'/></xs:restriction></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='b'><xs:restriction base='xs:string'><xs:length value='3'/></xs:restriction></xs:simpleType>"
    "<xs:simpleType name='d'><xs:restriction base='b'><xs:length value='4'/></xs:restriction></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='b'><xs:restriction base='xs:decimal'><xs:totalDigits value='5'/></xs:restriction></xs:simpleType>"
    "<xs:simpleType name='d'><xs:restriction base='b'><xs:totalDigits value='6'/></xs:restriction></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='b'><xs:restriction base='xs:decimal'><xs:fractionDigits value='2'/></xs:restriction></xs:simpleType>"
    "<xs:simpleType name='d'><xs:restriction base='b'><xs:fractionDigits value='3'/></xs:restriction></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='b'><xs:restriction base='xs:int'><xs:minExclusive value='0'/></xs:restriction></xs:simpleType>"
    "<xs:simpleType name='d'><xs:restriction base='b'><xs:minInclusive value='-1'/></xs:restriction></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='b'><xs:restriction base='xs:int'><xs:maxExclusive value='9'/></xs:restriction></xs:simpleType>"
    "<xs:simpleType name='d'><xs:restriction base='b'><xs:maxExclusive value='10'/></xs:restriction></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='b'><xs:restriction base='xs:string'><xs:whiteSpace value='collapse'/></xs:restriction></xs:simpleType>"
    "<xs:simpleType name='d'><xs:restriction base='b'><xs:whiteSpace value='preserve'/></xs:restriction></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='b'><xs:restriction base='xs:int'><xs:maxInclusive value='10'/><xs:fixed/></xs:restriction></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='b'><xs:restriction base='xs:int'><xs:maxInclusive value='10' fixed='true'/></xs:restriction></xs:simpleType>"
    "<xs:simpleType name='d'><xs:restriction base='b'><xs:maxInclusive value='9'/></xs:restriction></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='b'><xs:restriction base='xs:int'><xs:minInclusive value='5'/><xs:maxInclusive value='1'/></xs:restriction></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='b'><xs:restriction base='xs:string'><xs:length value='2'/><xs:minLength value='1'/></xs:restriction></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='b'><xs:restriction base='xs:decimal'><xs:totalDigits value='2'/><xs:fractionDigits value='3'/></xs:restriction></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='b'><xs:restriction base='xs:int'><xs:length value='2'/></xs:restriction></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='b'><xs:restriction base='xs:int'><xs:minInclusive value='abc'/></xs:restriction></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='b'><xs:restriction base='xs:int'><xs:enumeration value='x'/></xs:restriction></xs:simpleType></xs:schema>",
    /* final / block / derivation */
    "<xs:schema " XS "><xs:simpleType name='b' final='restriction'><xs:restriction base='xs:int'/></xs:simpleType>"
    "<xs:simpleType name='d'><xs:restriction base='b'/></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='b' final='list'><xs:restriction base='xs:int'/></xs:simpleType>"
    "<xs:simpleType name='d'><xs:list itemType='b'/></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='b' final='union'><xs:restriction base='xs:int'/></xs:simpleType>"
    "<xs:simpleType name='d'><xs:union memberTypes='b xs:string'/></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:complexType name='b' final='extension'><xs:sequence/></xs:complexType>"
    "<xs:complexType name='d'><xs:complexContent><xs:extension base='b'/></xs:complexContent></xs:complexType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='l'><xs:list itemType='xs:int'/></xs:simpleType>"
    "<xs:simpleType name='ll'><xs:list itemType='l'/></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:simpleType name='a'><xs:restriction base='b'/></xs:simpleType>"
    "<xs:simpleType name='b'><xs:restriction base='a'/></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:complexType name='c'><xs:simpleContent><xs:restriction base='xs:string'/></xs:simpleContent></xs:complexType></xs:schema>",
    /* particles, groups, references */
    "<xs:schema " XS "><xs:element name='r'><xs:complexType><xs:sequence><xs:element name='a' minOccurs='3' maxOccurs='2'/>"
    "</xs:sequence></xs:complexType></xs:element></xs:schema>",
    "<xs:schema " XS "><xs:element name='r'><xs:complexType><xs:all><xs:element name='a' maxOccurs='2'/></xs:all></xs:complexType></xs:element></xs:schema>",
    "<xs:schema " XS "><xs:group name='g'><xs:sequence><xs:group ref='g'/></xs:sequence></xs:group></xs:schema>",
    "<xs:schema " XS "><xs:attributeGroup name='g'><xs:attributeGroup ref='g'/></xs:attributeGroup></xs:schema>",
    "<xs:schema " XS "><xs:element name='r' type='undefinedType'/></xs:schema>",
    "<xs:schema " XS "><xs:element name='r' substitutionGroup='nothere'/></xs:schema>",
    "<xs:schema " XS "><xs:element name='r'><xs:complexType><xs:attribute name='a' type='xs:int' default='1' use='required'/>"
    "</xs:complexType></xs:element></xs:schema>",
    "<xs:schema " XS "><xs:element name='r'><xs:complexType><xs:attribute name='a' type='xs:int' default='x'/>"
    "</xs:complexType></xs:element></xs:schema>",
    "<xs:schema " XS "><xs:element name='r'><xs:complexType><xs:attribute name='a'/><xs:attribute name='a'/>"
    "</xs:complexType></xs:element></xs:schema>",
    "<xs:schema " XS "><xs:element name='r' type='xs:int' default='1' fixed='1'/></xs:schema>",
    "<xs:schema " XS "><xs:element name='r'/><xs:element name='r'/></xs:schema>",
    "<xs:schema " XS "><xs:element name='r'><xs:key name='k'><xs:selector xpath='a'/></xs:key></xs:element></xs:schema>",
    "<xs:schema " XS "><xs:element name='r'><xs:key name='k'><xs:selector xpath='a['/><xs:field xpath='@x'/></xs:key></xs:element></xs:schema>",
    "<xs:schema " XS "><xs:element name='r'><xs:keyref name='kr' refer='missing'><xs:selector xpath='a'/><xs:field xpath='@x'/></xs:keyref></xs:element></xs:schema>",
    "<xs:schema " XS "><xs:import namespace='urn:x' schemaLocation='does-not-exist.xsd'/><xs:element name='r' xmlns:x='urn:x' type='x:t'/></xs:schema>",
    "<xs:schema " XS "><xs:redefine schemaLocation='does-not-exist.xsd'/></xs:schema>",
    "<xs:schema " XS "><xs:element name='r'><xs:simpleType><xs:restriction base='xs:string'><xs:pattern value='['/></xs:restriction></xs:simpleType></xs:element></xs:schema>",
    "<xs:schema " XS "><xs:unknownThing/></xs:schema>",
    "<xs:schema " XS "><xs:element name='r' minOccurs='0'/></xs:schema>",
    "<xs:schema " XS "><xs:complexType name='c' mixed='maybe'/></xs:schema>",
    "<notaschema/>",
};

/* CHARACTERIZATION: schemas that break a constraint of XML Schema 1.0 but that
 * libxml2 compiles anyway (it does not implement these checks):
 *   0 minLength > maxLength in one restriction (Part 2, 4.3.2.4 minLength-less-than-equal-to-maxLength)
 *   1 two local elements with the same name and different types in one model
 *     (Part 1, 3.8.6 Element Declarations Consistent)
 *   2 xs:NOTATION used directly as an element type (Part 2, 3.2.19) */
static const char *ACCEPTED_GAPS[] = {
    "<xs:schema " XS "><xs:simpleType name='b'><xs:restriction base='xs:string'><xs:minLength value='5'/><xs:maxLength value='1'/></xs:restriction></xs:simpleType></xs:schema>",
    "<xs:schema " XS "><xs:element name='r'><xs:complexType><xs:sequence><xs:element name='a' type='xs:int'/>"
    "<xs:element name='a' type='xs:string'/></xs:sequence></xs:complexType></xs:element></xs:schema>",
    "<xs:schema " XS "><xs:element name='r' type='xs:NOTATION'/></xs:schema>",
};

int main(void) {
    gen_quiet();
    char name[96];
    for (int i = 0; i < 3; i++) {
        xmlSchemaPtr g = compile(ACCEPTED_GAPS[i]);
        snprintf(name, sizeof name, "xsd-0.%d known gap: schema compiles (characterization)", i);
        CHECK(name, g != NULL);
        xmlSchemaFree(g);
    }
    int nb = (int) (sizeof BADXSD / sizeof *BADXSD), rejected = 0;
    for (int i = 0; i < nb; i++) {
        xmlSchemaPtr s = compile(BADXSD[i]);
        snprintf(name, sizeof name, "xsd-1.%02d schema breaking a constraint is rejected", i);
        CHECK(name, s == NULL);
        if (!s) rejected++;
        xmlSchemaFree(s);
    }
    printf("info: %d of %d bad schemas rejected\n", rejected, nb);

    /* 2.x identity constraints */
    xmlSchemaPtr s = compile(
        "<xs:schema " XS "><xs:element name='lib'><xs:complexType><xs:sequence>"
        " <xs:element name='book' maxOccurs='unbounded'><xs:complexType><xs:sequence>"
        "  <xs:element name='isbn' type='xs:string'/><xs:element name='ed' type='xs:int' minOccurs='0'/>"
        "  <xs:element name='note' minOccurs='0' maxOccurs='unbounded'><xs:complexType><xs:attribute name='id' type='xs:string'/></xs:complexType></xs:element>"
        " </xs:sequence><xs:attribute name='code' type='xs:string'/></xs:complexType></xs:element>"
        " <xs:element name='loan' minOccurs='0' maxOccurs='unbounded'><xs:complexType><xs:attribute name='book' type='xs:string'/>"
        "  <xs:attribute name='ed' type='xs:int'/></xs:complexType></xs:element>"
        "</xs:sequence></xs:complexType>"
        " <xs:key name='bk'><xs:selector xpath='book'/><xs:field xpath='isbn'/><xs:field xpath='ed'/></xs:key>"
        " <xs:unique name='code'><xs:selector xpath='.//book'/><xs:field xpath='@code'/></xs:unique>"
        " <xs:unique name='notes'><xs:selector xpath='book/note|.//note'/><xs:field xpath='@id'/></xs:unique>"
        " <xs:keyref name='lr' refer='bk'><xs:selector xpath='loan'/><xs:field xpath='@book'/><xs:field xpath='@ed'/></xs:keyref>"
        "</xs:element></xs:schema>");
    CHECK("xsd-2.0 schema with key, unique and keyref compiles", s != NULL);
    if (s) {
        CHECK("xsd-2.1 unique keys and matching keyref are valid", validate(s,
              "<lib><book code='a'><isbn>1</isbn><ed>1</ed><note id='n1'/></book><book code='b'><isbn>1</isbn><ed>2</ed></book>"
              "<loan book='1' ed='2'/></lib>") == 0);
        CHECK("xsd-2.2 duplicate composite key is invalid", validate(s,
              "<lib><book><isbn>1</isbn><ed>1</ed></book><book><isbn>1</isbn><ed>1</ed></book></lib>") > 0);
        CHECK("xsd-2.3 missing key field is invalid", validate(s, "<lib><book><isbn>1</isbn></book></lib>") > 0);
        CHECK("xsd-2.4 duplicate unique value is invalid", validate(s,
              "<lib><book code='x'><isbn>1</isbn><ed>1</ed></book><book code='x'><isbn>2</isbn><ed>1</ed></book></lib>") > 0);
        CHECK("xsd-2.5 keyref without a matching key is invalid", validate(s,
              "<lib><book><isbn>1</isbn><ed>1</ed></book><loan book='1' ed='9'/></lib>") > 0);
        CHECK("xsd-2.6 unique over a union selector", validate(s,
              "<lib><book><isbn>1</isbn><ed>1</ed><note id='n'/><note id='n'/></book></lib>") > 0);
        CHECK("xsd-2.7 typed key values: ed 01 equals ed 1 (xs:int value space)", validate(s,
              "<lib><book><isbn>1</isbn><ed>1</ed></book><book><isbn>1</isbn><ed>01</ed></book></lib>") > 0);
        xmlSchemaFree(s);
    }

    /* 3.x substitution groups, abstract, block, xsi:type, nil */
    s = compile(
        "<xs:schema " XS ">"
        " <xs:complexType name='base'><xs:sequence><xs:element name='v' type='xs:string'/></xs:sequence></xs:complexType>"
        " <xs:complexType name='ext'><xs:complexContent><xs:extension base='base'><xs:sequence>"
        "  <xs:element name='w' type='xs:int'/></xs:sequence><xs:attribute name='x' type='xs:boolean'/></xs:extension></xs:complexContent></xs:complexType>"
        " <xs:complexType name='res'><xs:complexContent><xs:restriction base='base'><xs:sequence>"
        "  <xs:element name='v' type='xs:string' fixed='only'/></xs:sequence></xs:restriction></xs:complexContent></xs:complexType>"
        " <xs:complexType name='noext' block='extension'><xs:sequence><xs:element name='v' type='xs:string'/></xs:sequence></xs:complexType>"
        " <xs:complexType name='noext2'><xs:complexContent><xs:extension base='noext'/></xs:complexContent></xs:complexType>"
        " <xs:element name='head' type='base' abstract='true'/>"
        " <xs:element name='m1' type='ext' substitutionGroup='head'/>"
        " <xs:element name='m2' type='res' substitutionGroup='head'/>"
        " <xs:element name='r'><xs:complexType><xs:sequence>"
        "  <xs:element ref='head' maxOccurs='unbounded'/>"
        "  <xs:element name='t' type='base' minOccurs='0' maxOccurs='unbounded'/>"
        "  <xs:element name='nb' type='noext' minOccurs='0'/>"
        "  <xs:element name='n' type='xs:int' nillable='true' minOccurs='0'/>"
        "  <xs:element name='nn' type='xs:int' minOccurs='0'/>"
        "  <xs:element name='fx' type='xs:string' fixed='F' minOccurs='0'/>"
        "  <xs:element name='df' type='xs:decimal' default='1.50' minOccurs='0'/>"
        " </xs:sequence></xs:complexType></xs:element></xs:schema>");
    CHECK("xsd-3.0 schema with substitution groups and derivations compiles", s != NULL);
    if (s) {
        const char *XSI = " xmlns:xsi='http://www.w3.org/2001/XMLSchema-instance'";
        char buf[1024];
        CHECK("xsd-3.1 members of the substitution group are accepted", validate(s,
              "<r><m1><v>a</v><w>1</w></m1><m2><v>only</v></m2></r>") == 0);
        CHECK("xsd-3.2 the abstract head itself is invalid", validate(s, "<r><head><v>a</v></head></r>") > 0);
        CHECK("xsd-3.3 fixed value in a restriction is enforced", validate(s, "<r><m2><v>other</v></m2></r>") > 0);
        snprintf(buf, sizeof buf, "<r%s><m1><v>a</v><w>1</w></m1><t xsi:type='ext' x='true'><v>b</v><w>2</w></t></r>", XSI);
        CHECK("xsd-3.4 xsi:type with a derived type is accepted", validate(s, buf) == 0);
        snprintf(buf, sizeof buf, "<r%s><m1><v>a</v><w>1</w></m1><t xsi:type='xs:int'>1</t></r>", XSI);
        CHECK("xsd-3.5 xsi:type with an unrelated type is invalid", validate(s, buf) > 0);
        snprintf(buf, sizeof buf, "<r%s><m1><v>a</v><w>1</w></m1><t xsi:type='nosuchtype'/></r>", XSI);
        CHECK("xsd-3.6 xsi:type naming an unknown type is invalid", validate(s, buf) > 0);
        snprintf(buf, sizeof buf, "<r%s><m1><v>a</v><w>1</w></m1><nb xsi:type='noext2'><v>c</v></nb></r>", XSI);
        CHECK("xsd-3.7 block='extension' forbids xsi:type of an extension", validate(s, buf) > 0);
        snprintf(buf, sizeof buf, "<r%s><m1><v>a</v><w>1</w></m1><n xsi:nil='true'/></r>", XSI);
        CHECK("xsd-3.8 xsi:nil on a nillable element is valid", validate(s, buf) == 0);
        snprintf(buf, sizeof buf, "<r%s><m1><v>a</v><w>1</w></m1><n xsi:nil='true'>5</n></r>", XSI);
        CHECK("xsd-3.9 a nilled element must be empty", validate(s, buf) > 0);
        snprintf(buf, sizeof buf, "<r%s><m1><v>a</v><w>1</w></m1><nn xsi:nil='true'/></r>", XSI);
        CHECK("xsd-3.10 xsi:nil on a non-nillable element is invalid", validate(s, buf) > 0);
        CHECK("xsd-3.11 fixed element value enforced", validate(s, "<r><m1><v>a</v><w>1</w></m1><fx>G</fx></r>") > 0);
        CHECK("xsd-3.12 empty element gets its default/fixed value", validate(s, "<r><m1><v>a</v><w>1</w></m1><fx/><df/></r>") == 0);
        snprintf(buf, sizeof buf, "<r%s xsi:schemaLocation='urn:a a.xsd' xsi:noNamespaceSchemaLocation='b.xsd'>"
                 "<m1><v>a</v><w>1</w></m1></r>", XSI);
        CHECK("xsd-3.13 schemaLocation hints are allowed", validate(s, buf) == 0);
        xmlSchemaFree(s);
    }

    /* 4.x include, import, redefine across files */
    gen_write("inc.xsd", "<xs:schema " XS " targetNamespace='urn:m' xmlns='urn:m'>"
              "<xs:simpleType name='code'><xs:restriction base='xs:string'><xs:length value='2'/></xs:restriction></xs:simpleType>"
              "<xs:complexType name='pt'><xs:sequence><xs:element name='x' type='xs:int' form='qualified'/></xs:sequence></xs:complexType>"
              "<xs:group name='g'><xs:sequence><xs:element name='ga' type='xs:int' form='qualified'/></xs:sequence></xs:group>"
              "<xs:attributeGroup name='ag'><xs:attribute name='a1' type='xs:int'/></xs:attributeGroup></xs:schema>");
    gen_write("imp.xsd", "<xs:schema " XS " targetNamespace='urn:o' elementFormDefault='qualified'>"
              "<xs:element name='other' type='xs:string'/>"
              "<xs:attribute name='oa' type='xs:int'/></xs:schema>");
    gen_write("chameleon.xsd", "<xs:schema " XS "><xs:simpleType name='cham'><xs:restriction base='xs:int'/></xs:simpleType></xs:schema>");
    gen_write("main.xsd", "<xs:schema " XS " targetNamespace='urn:m' xmlns='urn:m' xmlns:o='urn:o' elementFormDefault='qualified'>"
              "<xs:redefine schemaLocation='inc.xsd'>"
              " <xs:simpleType name='code'><xs:restriction base='code'><xs:pattern value='[A-Z]+'/></xs:restriction></xs:simpleType>"
              " <xs:complexType name='pt'><xs:complexContent><xs:extension base='pt'><xs:sequence><xs:element name='y' type='xs:int'/>"
              " </xs:sequence></xs:extension></xs:complexContent></xs:complexType>"
              " <xs:group name='g'><xs:sequence><xs:group ref='g'/><xs:element name='gb' type='xs:int'/></xs:sequence></xs:group>"
              " <xs:attributeGroup name='ag'><xs:attributeGroup ref='ag'/><xs:attribute name='a2' type='xs:int'/></xs:attributeGroup>"
              "</xs:redefine>"
              "<xs:import namespace='urn:o' schemaLocation='imp.xsd'/>"
              "<xs:include schemaLocation='chameleon.xsd'/>"
              "<xs:annotation><xs:documentation xml:lang='en'>doc</xs:documentation><xs:appinfo>info</xs:appinfo></xs:annotation>"
              "<xs:element name='r'><xs:annotation><xs:documentation>root</xs:documentation></xs:annotation><xs:complexType><xs:sequence>"
              " <xs:element name='c' type='code'/><xs:element name='p' type='pt'/><xs:group ref='g'/><xs:element ref='o:other'/>"
              " <xs:element name='ch' type='cham'/>"
              "</xs:sequence><xs:attributeGroup ref='ag'/><xs:attribute ref='o:oa'/></xs:complexType></xs:element></xs:schema>");
    xmlSchemaParserCtxtPtr pc = xmlSchemaNewParserCtxt("main.xsd");
    xmlSchemaSetParserStructuredErrors(pc, gen_silence_s, NULL);
    s = xmlSchemaParse(pc);
    xmlSchemaFreeParserCtxt(pc);
    CHECK("xsd-4.0 schema with redefine, import, chameleon include and annotations compiles", s != NULL);
    if (s) {
        const char *ok = "<r xmlns='urn:m' xmlns:o='urn:o' a1='1' a2='2' o:oa='3'><c>AB</c><p><x>1</x><y>2</y></p><ga>1</ga><gb>2</gb>"
                         "<o:other>s</o:other><ch>7</ch></r>";
        CHECK("xsd-4.1 instance using redefined, imported and included components is valid", validate(s, ok) == 0);
        CHECK("xsd-4.2 redefined simple type adds the pattern", validate(s,
              "<r xmlns='urn:m' xmlns:o='urn:o'><c>ab</c><p><x>1</x><y>2</y></p><ga>1</ga><gb>2</gb><o:other>s</o:other><ch>7</ch></r>") > 0);
        CHECK("xsd-4.3 redefined complex type requires the new element", validate(s,
              "<r xmlns='urn:m' xmlns:o='urn:o'><c>AB</c><p><x>1</x></p><ga>1</ga><gb>2</gb><o:other>s</o:other><ch>7</ch></r>") > 0);
        CHECK("xsd-4.4 chameleon-included type is in the including namespace", validate(s,
              "<r xmlns='urn:m' xmlns:o='urn:o'><c>AB</c><p><x>1</x><y>2</y></p><ga>1</ga><gb>2</gb><o:other>s</o:other><ch>x</ch></r>") > 0);
        xmlSchemaFree(s);
    }
    /* validate a file and a stream, and a subtree */
    s = compile("<xs:schema " XS "><xs:element name='r'><xs:complexType><xs:sequence><xs:element name='i' type='xs:int' maxOccurs='unbounded'/>"
                "</xs:sequence></xs:complexType></xs:element></xs:schema>");
    if (s) {
        gen_write("inst.xml", "<r><i>1</i><i>x</i></r>");
        xmlSchemaValidCtxtPtr v = xmlSchemaNewValidCtxt(s);
        xmlSchemaSetValidStructuredErrors(v, gen_silence_s, NULL);
        CHECK("xsd-5.0 xmlSchemaValidateFile reports the invalid file", xmlSchemaValidateFile(v, "inst.xml", 0) > 0);
        CHECK("xsd-5.1 xmlSchemaIsValid on the context", xmlSchemaIsValid(v) == 0);
        xmlDocPtr d = xmlReadMemory("<r><i>1</i><i>2</i></r>", 23, "x.xml", NULL, 0);
        xmlSchemaValidCtxtPtr v2 = xmlSchemaNewValidCtxt(s);
        int one = xmlSchemaValidateOneElement(v2, xmlDocGetRootElement(d));
        xmlSchemaFreeValidCtxt(v2);
        CHECK("xsd-5.2 xmlSchemaValidateOneElement on the root", one == 0);
        xmlFreeDoc(d);
        xmlParserInputBufferPtr in = xmlParserInputBufferCreateMem("<r><i>3</i></r>", 15, XML_CHAR_ENCODING_NONE);
        CHECK("xsd-5.3 xmlSchemaValidateStream", xmlSchemaValidateStream(v, in, XML_CHAR_ENCODING_NONE, NULL, NULL) == 0);
        xmlSchemaSetValidOptions(v, XML_SCHEMA_VAL_VC_I_CREATE);
        CHECK("xsd-5.4 xmlSchemaValidCtxtGetOptions", xmlSchemaValidCtxtGetOptions(v) == XML_SCHEMA_VAL_VC_I_CREATE);
        xmlSchemaFreeValidCtxt(v);
        xmlSchemaFree(s);
        remove("inst.xml");
    }
    remove("inc.xsd"); remove("imp.xsd"); remove("chameleon.xsd"); remove("main.xsd");
    GEN_DONE("gen_cov4_schemas");
}
#else
int main(void) {
    GEN_SKIP("xsd-*", "needs SCHEMAS");
    GEN_DONE("gen_cov4_schemas");
}
#endif
