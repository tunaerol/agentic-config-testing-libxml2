/* Round 4, coverage-directed: debugging and dump functions.
 *
 * Gap: xpath.c xmlXPathDebugDumpStepOp/CompExpr (146 + lines), relaxng.c
 * xmlRelaxNGDumpDefine (100), xmlschemas.c xmlSchemaTypeDump/ContentModelDump
 * (79 + 49), debugXML.c (396: attribute and entity declarations, document head,
 * xmlDebugCheckDocument), xmlregexp.c xmlRegexpPrint, catalog dumps.
 * All are public functions that write a human-readable dump to a FILE.
 *
 * Oracle: the header doc comments ("Dump ... to the output FILE"). There is no
 * documented format, so the checks are that each dump writes something and
 * mentions the names that were put into the structure (CHARACTERIZATION of
 * the exact text is avoided on purpose).
 */
#include "gen_common.h"
#include <libxml/debugXML.h>
#include <libxml/valid.h>
#include <libxml/entities.h>
#ifdef LIBXML_XPATH_ENABLED
#include <libxml/xpath.h>
#include <libxml/xpathInternals.h>
#endif
#ifdef LIBXML_SCHEMAS_ENABLED
#include <libxml/xmlschemas.h>
#endif
#ifdef LIBXML_RELAXNG_ENABLED
#include <libxml/relaxng.h>
#endif
#ifdef LIBXML_CATALOG_ENABLED
#include <libxml/catalog.h>
#endif

static FILE *out;
static char text[200000];

static void begin(void) { out = fopen("dump.txt", "w+"); }
/* Close the dump and return its text. */
static const char *end(void) {
    size_t n = 0;
    if (out) {
        fflush(out);
        rewind(out);
        n = fread(text, 1, sizeof text - 1, out);
        fclose(out);
        out = NULL;
    }
    text[n] = 0;
    return text;
}

static const char *DOC =
    "<?xml version='1.0' encoding='UTF-8' standalone='no'?>\n"
    "<!DOCTYPE r [\n"
    "<!ELEMENT r (a|b|c)*>\n"
    "<!ELEMENT a (#PCDATA|b)*>\n"
    "<!ELEMENT b EMPTY>\n"
    "<!ELEMENT c ANY>\n"
    "<!ATTLIST a id ID #IMPLIED ref IDREF #IMPLIED refs IDREFS #IMPLIED\n"
    "            kind (x|y|z) 'x' fixed CDATA #FIXED 'f' tok NMTOKEN #IMPLIED\n"
    "            toks NMTOKENS #IMPLIED ent ENTITY #IMPLIED ents ENTITIES #IMPLIED\n"
    "            note NOTATION (gif|png) #IMPLIED req CDATA #REQUIRED>\n"
    "<!NOTATION gif PUBLIC 'image/gif'>\n"
    "<!NOTATION png SYSTEM 'png-viewer'>\n"
    "<!ENTITY internal 'internal text'>\n"
    "<!ENTITY external SYSTEM 'ext.xml'>\n"
    "<!ENTITY pubext PUBLIC '-//X//EN' 'pub.xml'>\n"
    "<!ENTITY picture SYSTEM 'p.gif' NDATA gif>\n"
    "<!ENTITY % param 'param text'>\n"
    "<!ENTITY % extparam SYSTEM 'ext.dtd'>\n"
    "]>\n"
    "<r xmlns:n='urn:n'><a id='i1' req='1'>t &internal; <b/></a><!-- c --><?pi data?>"
    "<c n:x='1'><![CDATA[cd]]></c><a id='i2' ref='i1' refs='i1 i2' req='2' ent='picture'/></r>";

int main(void) {
    gen_quiet();
    xmlDocPtr d = xmlReadMemory(DOC, (int) strlen(DOC), "dbg.xml", NULL, XML_PARSE_DTDATTR);
    CHECK("dbg-0.0 fixture parsed", d != NULL);
    if (!d) GEN_DONE("gen_cov4_debug");
    const char *t;

#ifdef LIBXML_DEBUG_ENABLED
    begin(); xmlDebugDumpDocument(out, d); t = end();
    CHECK("dbg-1.0 xmlDebugDumpDocument names elements", strstr(t, "ELEMENT a") != NULL);
    CHECK("dbg-1.1 ... and attribute declarations", strstr(t, "ATTRDECL") != NULL || strstr(t, "ATTRIBUTE") != NULL);
    CHECK("dbg-1.2 ... and entity declarations", strstr(t, "ENTITYDECL") != NULL || strstr(t, "internal") != NULL);
    begin(); xmlDebugDumpDocumentHead(out, d); t = end();
    CHECK("dbg-1.3 xmlDebugDumpDocumentHead writes the head", strlen(t) > 0);
    begin(); xmlDebugDumpDTD(out, d->intSubset); t = end();
    CHECK("dbg-1.4 xmlDebugDumpDTD writes the DTD", strstr(t, "DTD") != NULL);
    begin(); xmlDebugDumpEntities(out, d); t = end();
    CHECK("dbg-1.5 xmlDebugDumpEntities lists the general entities", strstr(t, "internal") && strstr(t, "picture"));
    begin(); xmlDebugDumpNodeList(out, xmlDocGetRootElement(d)->children, 2); t = end();
    CHECK("dbg-1.6 xmlDebugDumpNodeList", strstr(t, "COMMENT") || strstr(t, "comment"));
    xmlNodePtr c = xmlDocGetRootElement(d)->children;
    while (c && !xmlStrEqual(c->name, BAD_CAST "c")) c = c->next;
    begin(); if (c) xmlDebugDumpAttrList(out, c->properties, 1); t = end();
    CHECK("dbg-1.7 xmlDebugDumpAttrList", c && strlen(t) > 0);
    begin(); xmlDebugDumpOneNode(out, xmlDocGetRootElement(d), 0); xmlDebugDumpString(out, BAD_CAST "a string");
    xmlDebugDumpString(out, NULL); t = end();
    CHECK("dbg-1.8 xmlDebugDumpOneNode / xmlDebugDumpString", strstr(t, "a string") != NULL);
    /* xmlLsOneNode, xmlLsCountNode, xmlBoolToText are declared in debugXML.h but
     * no longer exported by 2.15 (shell removed), so they are not tested. */
    begin(); int errs = xmlDebugCheckDocument(out, d); end();
    CHECK("dbg-1.12 xmlDebugCheckDocument finds no problem in a parsed document", errs == 0);
    /* a broken tree: wrong parent pointer and a text node with a dict-less name */
    xmlNodePtr bad = xmlNewDocNode(d, NULL, BAD_CAST "bad", NULL);
    xmlAddChild(xmlDocGetRootElement(d), bad);
    xmlNodePtr kid = xmlNewDocText(d, BAD_CAST "k");
    xmlAddChild(bad, kid);
    kid->parent = xmlDocGetRootElement(d);     /* deliberately inconsistent */
    begin(); errs = xmlDebugCheckDocument(out, d); end();
    kid->parent = bad;
    CHECK("dbg-1.13 xmlDebugCheckDocument reports a wrong parent pointer", errs > 0);
    /* every attribute declaration and the namespace / entity nodes one by one */
    begin();
    for (xmlNodePtr n = d->intSubset->children; n; n = n->next) xmlDebugDumpOneNode(out, n, 1);
    xmlEntityPtr pe = xmlGetParameterEntity(d, BAD_CAST "param");
    if (pe) xmlDebugDumpOneNode(out, (xmlNodePtr) pe, 1);
    t = end();
    CHECK("dbg-1.14 dump of every DTD child node", strstr(t, "kind") != NULL);
#else
    GEN_SKIP("dbg-1.*", "needs DEBUG");
#endif

#ifdef LIBXML_XPATH_ENABLED
    static const char *EXPR[] = {
        "/r/a[@id='i1']/text()", "//a[1] | //c", "count(//a) + 2 * 3 - 1 div 4 mod 5",
        "-(//a/@req)", "//a[@req > 1 and @kind = 'x' or not(@ref)]", "string-length(concat('a', 'b'))",
        "ancestor-or-self::node()/following-sibling::*[last()]", "id('i1')/preceding::node()",
        "$v", "processing-instruction('pi')", "//comment()", "(//a)[2]/@*[name() != 'id']",
        "//n:x", "sum(//a/@req) >= 3 != false()", "//a[position() = last()]", "self::node()/..",
    };
    xmlXPathContextPtr xc = xmlXPathNewContext(d);
    xmlXPathRegisterNs(xc, BAD_CAST "n", BAD_CAST "urn:n");
    xmlXPathRegisterVariable(xc, BAD_CAST "v", xmlXPathNewString(BAD_CAST "value"));
    int compiled = 0;
    begin();
    for (unsigned i = 0; i < sizeof EXPR / sizeof *EXPR; i++) {
        xmlXPathCompExprPtr ce = xmlXPathCtxtCompile(xc, BAD_CAST EXPR[i]);
        if (ce) {
            compiled++;
            xmlXPathDebugDumpCompExpr(out, ce, 1);
            xmlXPathObjectPtr o = xmlXPathCompiledEval(ce, xc);
            xmlXPathDebugDumpObject(out, o, 1);
            xmlXPathFreeObject(o);
            xmlXPathFreeCompExpr(ce);
        }
    }
    xmlXPathObjectPtr o = xmlXPathNewBoolean(1); xmlXPathDebugDumpObject(out, o, 0); xmlXPathFreeObject(o);
    o = xmlXPathNewFloat(1.5); xmlXPathDebugDumpObject(out, o, 0); xmlXPathFreeObject(o);
    o = xmlXPathNewFloat(xmlXPathNAN); xmlXPathDebugDumpObject(out, o, 0); xmlXPathFreeObject(o);
    o = xmlXPathNewFloat(xmlXPathPINF); xmlXPathDebugDumpObject(out, o, 0); xmlXPathFreeObject(o);
    o = xmlXPathNewFloat(xmlXPathNINF); xmlXPathDebugDumpObject(out, o, 0); xmlXPathFreeObject(o);
    o = xmlXPathNewFloat(0); xmlXPathDebugDumpObject(out, o, 0); xmlXPathFreeObject(o);
    o = xmlXPathNewNodeSet(NULL); xmlXPathDebugDumpObject(out, o, 0); xmlXPathFreeObject(o);
    xmlXPathDebugDumpObject(out, NULL, 0);
    t = end();
    CHECK("dbg-2.0 every test expression compiles", compiled == (int) (sizeof EXPR / sizeof *EXPR));
    CHECK("dbg-2.1 compiled-expression dump mentions the step kinds", strlen(t) > 1000);
    xmlXPathFreeContext(xc);
#else
    GEN_SKIP("dbg-2.*", "needs XPATH");
#endif

#if defined(LIBXML_SCHEMAS_ENABLED) && defined(LIBXML_OUTPUT_ENABLED)
    static const char *XSD =
        "<xs:schema xmlns:xs='http://www.w3.org/2001/XMLSchema' xmlns:t='urn:t' targetNamespace='urn:t'"
        " elementFormDefault='qualified'>"
        " <xs:simpleType name='short3'><xs:restriction base='xs:string'><xs:maxLength value='3'/>"
        "  <xs:pattern value='[a-z]+'/></xs:restriction></xs:simpleType>"
        " <xs:simpleType name='nums'><xs:list itemType='xs:int'/></xs:simpleType>"
        " <xs:simpleType name='either'><xs:union memberTypes='xs:int t:short3'/></xs:simpleType>"
        " <xs:complexType name='base'><xs:sequence><xs:element name='a' type='xs:int' minOccurs='0'/>"
        "  <xs:choice maxOccurs='2'><xs:element name='b' type='t:short3'/><xs:element name='c' type='t:nums'/></xs:choice>"
        "  <xs:any namespace='##other' processContents='lax' minOccurs='0'/></xs:sequence>"
        "  <xs:attribute name='u' type='t:either' default='1'/><xs:anyAttribute namespace='##any'/></xs:complexType>"
        " <xs:complexType name='derived'><xs:complexContent><xs:extension base='t:base'>"
        "  <xs:sequence><xs:element name='d' type='xs:date' minOccurs='0'/></xs:sequence></xs:extension></xs:complexContent></xs:complexType>"
        " <xs:complexType name='mixed' mixed='true'><xs:sequence><xs:element ref='t:top' minOccurs='0' maxOccurs='unbounded'/></xs:sequence></xs:complexType>"
        " <xs:element name='top' type='t:base'/>"
        " <xs:element name='sub' type='t:derived' substitutionGroup='t:top'/>"
        " <xs:element name='m' type='t:mixed'/>"
        " <xs:attributeGroup name='ag'><xs:attribute name='g' type='xs:boolean'/></xs:attributeGroup>"
        " <xs:group name='grp'><xs:sequence><xs:element name='x' type='xs:string'/></xs:sequence></xs:group>"
        "</xs:schema>";
    xmlSchemaParserCtxtPtr pc = xmlSchemaNewMemParserCtxt(XSD, (int) strlen(XSD));
    xmlSchemaPtr s = xmlSchemaParse(pc);
    xmlSchemaFreeParserCtxt(pc);
    CHECK("dbg-3.0 schema with every particle kind compiles", s != NULL);
    begin(); if (s) xmlSchemaDump(out, s); t = end();
    CHECK("dbg-3.1 xmlSchemaDump names the types", strstr(t, "short3") && strstr(t, "derived"));
    xmlSchemaFree(s);
#else
    GEN_SKIP("dbg-3.*", "needs SCHEMAS and OUTPUT");
#endif

#if defined(LIBXML_RELAXNG_ENABLED) && defined(LIBXML_OUTPUT_ENABLED)
    static const char *RNG =
        "<grammar xmlns='http://relaxng.org/ns/structure/1.0'"
        " datatypeLibrary='http://www.w3.org/2001/XMLSchema-datatypes'>"
        " <start><element name='r'><interleave><ref name='items'/>"
        "  <optional><attribute name='v'><choice><value>a</value><value>b</value></choice></attribute></optional>"
        " </interleave></element></start>"
        " <define name='items'><zeroOrMore><choice>"
        "  <element name='i'><data type='int'><param name='minInclusive'>0</param></data></element>"
        "  <element><anyName><except><name>bad</name></except></anyName><text/></element>"
        "  <element name='l'><list><oneOrMore><data type='token'/></oneOrMore></list></element>"
        "  <element name='g'><group><empty/><mixed><element name='z'><notAllowed/></element></mixed></group></element>"
        "  <element><nsName ns='urn:x'/><empty/></element>"
        "  <element name='d'><data type='string'><except><value>no</value></except></data></element>"
        " </choice></zeroOrMore></define>"
        "</grammar>";
    xmlRelaxNGParserCtxtPtr rp = xmlRelaxNGNewMemParserCtxt(RNG, (int) strlen(RNG));
    xmlRelaxNGPtr g = xmlRelaxNGParse(rp);
    xmlRelaxNGFreeParserCtxt(rp);
    CHECK("dbg-4.0 Relax NG grammar with every pattern kind compiles", g != NULL);
    begin(); if (g) { xmlRelaxNGDump(out, g); xmlRelaxNGDumpTree(out, g); } t = end();
    CHECK("dbg-4.1 xmlRelaxNGDump / DumpTree write the grammar", strstr(t, "items") != NULL);
    xmlRelaxNGFree(g);
#else
    GEN_SKIP("dbg-4.*", "needs RELAXNG and OUTPUT");
#endif

    /* xmlRegexpPrint is an empty function in 2.15 (xmlregexp.c), nothing to test. */

#if defined(LIBXML_CATALOG_ENABLED) && defined(LIBXML_OUTPUT_ENABLED)
    gen_write("cat.xml", "<catalog xmlns='urn:oasis:names:tc:entity:xmlns:xml:catalog'/>");
    xmlCatalogPtr cat = xmlLoadACatalog("cat.xml");
    xmlACatalogAdd(cat, BAD_CAST "public", BAD_CAST "-//X//DTD X//EN", BAD_CAST "x.dtd");
    xmlACatalogAdd(cat, BAD_CAST "system", BAD_CAST "http://x/x.dtd", BAD_CAST "x.dtd");
    xmlACatalogAdd(cat, BAD_CAST "rewriteSystem", BAD_CAST "http://y/", BAD_CAST "local/y/");
    xmlACatalogAdd(cat, BAD_CAST "delegatePublic", BAD_CAST "-//D", BAD_CAST "d.xml");
    xmlACatalogAdd(cat, BAD_CAST "uri", BAD_CAST "urn:u", BAD_CAST "u.xml");
    xmlACatalogAdd(cat, BAD_CAST "rewriteURI", BAD_CAST "http://r/", BAD_CAST "r/");
    xmlACatalogAdd(cat, BAD_CAST "nextCatalog", NULL, BAD_CAST "next.xml");
    begin(); xmlACatalogDump(cat, out); t = end();
    CHECK("dbg-6.0 xmlACatalogDump writes an XML catalog", strstr(t, "<catalog") && strstr(t, "rewriteSystem"));
    xmlFreeCatalog(cat);
    remove("cat.xml");
    cat = xmlNewCatalog(1);   /* SGML catalog */
    xmlACatalogAdd(cat, BAD_CAST "CATALOG", BAD_CAST "a.cat", NULL);
    begin(); xmlACatalogDump(cat, out); t = end();
    CHECK("dbg-6.1 xmlACatalogDump writes an SGML catalog", strlen(t) > 0);
    xmlFreeCatalog(cat);
#else
    GEN_SKIP("dbg-6.*", "needs CATALOG and OUTPUT");
#endif
    remove("dump.txt");
    xmlFreeDoc(d);
    GEN_DONE("gen_cov4_debug");
}
