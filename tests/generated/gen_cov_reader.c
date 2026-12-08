/* Coverage round: xmlreader.c (54% of lines run by libxml2's own tests).
 * Oracle: xmlreader.h (modelled on the C# XmlTextReader: node types, depth,
 * attribute navigation) and the input document itself. */
#include "gen_common.h"
#ifdef LIBXML_READER_ENABLED
#include <libxml/xmlreader.h>
#ifdef LIBXML_SCHEMAS_ENABLED
#include <libxml/xmlschemas.h>
#endif

static const char src[] =
"<?xml version='1.0' standalone='yes'?>\n"
"<!DOCTYPE r [<!ELEMENT r ANY><!ATTLIST r d CDATA 'dflt'><!ENTITY e 'ENT'>]>\n"
"<r xmlns='urn:d' xmlns:p='urn:p' a='1' p:b=\"2\" xml:lang='tr' xml:base='http://h/'>"
"<!--c--><?pi x?><p:x/>text&amp;more<![CDATA[cd]]><y z='3'>in<w/>ner</y><e>&e;</e></r>";
static int streq_free(xmlChar *s, const char *want) { int r = s && strcmp((char *) s, want) == 0; if (!r) printf("     got '%s'\n", s ? (char *) s : "(null)"); xmlFree(s); return r; }
#endif

int main(void) {
#ifdef LIBXML_READER_ENABLED
    gen_quiet();
    xmlTextReaderPtr rd = xmlReaderForMemory(src, sizeof(src) - 1, "r.xml", NULL, XML_PARSE_DTDATTR);
    int types[64], depths[64], n = 0;
    while (xmlTextReaderRead(rd) == 1 && n < 64) {
        types[n] = xmlTextReaderNodeType(rd);
        depths[n] = xmlTextReaderDepth(rd);
        if (types[n] == XML_READER_TYPE_ELEMENT && strcmp((char *) xmlTextReaderConstLocalName(rd), "r") == 0) {
            /* attribute navigation on the root */
            CHECK("cov_reader-1.1 attribute count incl. ns decls and default", xmlTextReaderAttributeCount(rd) == 7);
            CHECK("cov_reader-1.2 GetAttribute", streq_free(xmlTextReaderGetAttribute(rd, BAD_CAST "a"), "1"));
            CHECK("cov_reader-1.3 GetAttributeNs", streq_free(xmlTextReaderGetAttributeNs(rd, BAD_CAST "b", BAD_CAST "urn:p"), "2"));
            CHECK("cov_reader-1.4 defaulted attribute", streq_free(xmlTextReaderGetAttribute(rd, BAD_CAST "d"), "dflt"));
            CHECK("cov_reader-1.5 LookupNamespace", streq_free(xmlTextReaderLookupNamespace(rd, BAD_CAST "p"), "urn:p"));
            CHECK("cov_reader-1.6 default namespace", streq_free(xmlTextReaderLookupNamespace(rd, NULL), "urn:d"));
            CHECK("cov_reader-1.7 xml:lang", streq_free(xmlTextReaderXmlLang(rd), "tr"));
            CHECK("cov_reader-1.8 base URI", streq_free(xmlTextReaderBaseUri(rd), "http://h/"));
            int seen = 0, nsdecl = 0, dflt = 0, dq = 0;
            if (xmlTextReaderMoveToFirstAttribute(rd) == 1) {
                do {
                    seen++;
                    nsdecl += xmlTextReaderIsNamespaceDecl(rd) == 1;
                    dflt += xmlTextReaderIsDefault(rd) == 1;
                    if (strcmp((char *) xmlTextReaderConstName(rd), "p:b") == 0) dq = xmlTextReaderQuoteChar(rd);
                } while (xmlTextReaderMoveToNextAttribute(rd) == 1);
            }
            CHECK("cov_reader-1.9 iterate attributes", seen == 7 && nsdecl == 2);
            /* FINDING (kept failing on purpose): xmlreader.h documents IsDefault as "1 if
             * defaulted" from the DTD or schema, but xmlreader.c:3558 always returns 0. */
            CHECK("cov_reader-1.9b IsDefault marks the DTD-defaulted attribute", dflt == 1);
            CHECK("cov_reader-1.10 quote char", dq == '"');
            CHECK("cov_reader-1.11 MoveToAttributeNo + value", xmlTextReaderMoveToAttributeNo(rd, 2) == 1 && xmlTextReaderHasValue(rd) == 1);
            CHECK("cov_reader-1.12 MoveToAttribute by name", xmlTextReaderMoveToAttribute(rd, BAD_CAST "a") == 1 &&
                  xmlTextReaderReadAttributeValue(rd) == 1 && xmlTextReaderNodeType(rd) == XML_READER_TYPE_TEXT);
            CHECK("cov_reader-1.13 MoveToAttributeNs", xmlTextReaderMoveToAttributeNs(rd, BAD_CAST "b", BAD_CAST "urn:p") == 1 &&
                  strcmp((char *) xmlTextReaderConstPrefix(rd), "p") == 0);
            CHECK("cov_reader-1.14 MoveToElement", xmlTextReaderMoveToElement(rd) == 1 && xmlTextReaderNodeType(rd) == XML_READER_TYPE_ELEMENT);
            CHECK("cov_reader-1.15 missing attribute", xmlTextReaderGetAttribute(rd, BAD_CAST "zz") == NULL &&
                  xmlTextReaderMoveToAttribute(rd, BAD_CAST "zz") == 0);
            CHECK("cov_reader-1.16 namespace URI", strcmp((char *) xmlTextReaderConstNamespaceUri(rd), "urn:d") == 0);
        }
        if (types[n] == XML_READER_TYPE_ELEMENT && strcmp((char *) xmlTextReaderConstLocalName(rd), "y") == 0) {
            /* Revised in round 1: the in-scope default namespace is re-declared on <w>
             * when the subtree is serialized on its own (namespace fix-up of xmlsave). */
            CHECK("cov_reader-2.1 inner XML", streq_free(xmlTextReaderReadInnerXml(rd), "in<w xmlns=\"urn:d\"/>ner"));
            xmlChar *outer = xmlTextReaderReadOuterXml(rd);
            CHECK("cov_reader-2.2 outer XML", outer && strstr((char *) outer, "<y") && strstr((char *) outer, "z=\"3\">in<w/>ner</y>"));
            xmlFree(outer);
            CHECK("cov_reader-2.3 ReadString", streq_free(xmlTextReaderReadString(rd), "inner"));
            xmlNodePtr ex = xmlTextReaderExpand(rd);
            CHECK("cov_reader-2.4 Expand subtree", ex && xmlChildElementCount(ex) == 1);
            CHECK("cov_reader-2.5 Next skips subtree", xmlTextReaderNext(rd) == 1 &&
                  strcmp((char *) xmlTextReaderConstLocalName(rd), "e") == 0);
            types[++n] = xmlTextReaderNodeType(rd); depths[n] = xmlTextReaderDepth(rd);
        }
        if (types[n] == XML_READER_TYPE_ELEMENT && strcmp((char *) xmlTextReaderConstLocalName(rd), "x") == 0)
            CHECK("cov_reader-2.6 empty element", xmlTextReaderIsEmptyElement(rd) == 1);
        n++;
    }
    CHECK("cov_reader-3.1 standalone", xmlTextReaderStandalone(rd) == 1);
    CHECK("cov_reader-3.2 version", strcmp((char *) xmlTextReaderConstXmlVersion(rd), "1.0") == 0);
    CHECK("cov_reader-3.3 ended", xmlTextReaderReadState(rd) == XML_TEXTREADER_MODE_EOF);
    /* doctype, root, comment, PI, x, text(text&more), CDATA, y, e, text(ENT), /e, /r */
    int want[] = {XML_READER_TYPE_DOCUMENT_TYPE, XML_READER_TYPE_ELEMENT, XML_READER_TYPE_COMMENT,
                  XML_READER_TYPE_PROCESSING_INSTRUCTION, XML_READER_TYPE_ELEMENT, XML_READER_TYPE_TEXT,
                  XML_READER_TYPE_CDATA, XML_READER_TYPE_ELEMENT, XML_READER_TYPE_ELEMENT};
    int ok = n >= 9;
    for (int i = 0; ok && i < 9; i++) ok = types[i] == want[i];
    CHECK("cov_reader-3.4 node type sequence", ok);
    CHECK("cov_reader-3.5 depths", n >= 3 && depths[0] == 0 && depths[1] == 0 && depths[2] == 1);
    xmlFreeTextReader(rd);

    /* entity substitution through a parser property */
    rd = xmlReaderForMemory(src, sizeof(src) - 1, "r.xml", NULL, 0);
    xmlTextReaderSetParserProp(rd, XML_PARSER_SUBST_ENTITIES, 1);
    CHECK("cov_reader-4.1 parser prop read back", xmlTextReaderGetParserProp(rd, XML_PARSER_SUBST_ENTITIES) == 1);
    int found = 0;
    while (xmlTextReaderRead(rd) == 1)
        if (xmlTextReaderNodeType(rd) == XML_READER_TYPE_TEXT && xmlTextReaderConstValue(rd) &&
            strcmp((char *) xmlTextReaderConstValue(rd), "ENT") == 0) found = 1;
    CHECK("cov_reader-4.2 entity substituted", found);
    xmlFreeTextReader(rd);

    /* DTD validation through the reader */
    static const char inv[] = "<!DOCTYPE r [<!ELEMENT r (a)><!ELEMENT a EMPTY>]><r><b/></r>";
#ifdef LIBXML_VALID_ENABLED
    rd = xmlReaderForMemory(inv, sizeof(inv) - 1, "v.xml", NULL, XML_PARSE_DTDVALID);
    while (xmlTextReaderRead(rd) == 1) ;
    CHECK("cov_reader-5.1 reader reports invalid", xmlTextReaderIsValid(rd) == 0);
    xmlFreeTextReader(rd);
#else
    GEN_SKIP("cov_reader-5.1", "needs VALID");
#endif
#ifdef LIBXML_SCHEMAS_ENABLED
    gen_write("rs.xsd", "<xs:schema xmlns:xs='http://www.w3.org/2001/XMLSchema'><xs:element name='n' type='xs:int'/></xs:schema>");
    static const char good[] = "<n>5</n>", bad[] = "<n>five</n>";
    rd = xmlReaderForMemory(good, sizeof(good) - 1, "g.xml", NULL, 0);
    CHECK("cov_reader-5.2 schema attached", xmlTextReaderSchemaValidate(rd, "rs.xsd") == 0);
    while (xmlTextReaderRead(rd) == 1) ;
    CHECK("cov_reader-5.3 schema-valid stream", xmlTextReaderIsValid(rd) == 1);
    xmlFreeTextReader(rd);
    rd = xmlReaderForMemory(bad, sizeof(bad) - 1, "b.xml", NULL, 0);
    xmlTextReaderSchemaValidate(rd, "rs.xsd");
    while (xmlTextReaderRead(rd) == 1) ;
    CHECK("cov_reader-5.4 schema-invalid stream", xmlTextReaderIsValid(rd) == 0);
    xmlFreeTextReader(rd);
    remove("rs.xsd");
#else
    GEN_SKIP("cov_reader-5.2..5.4", "needs SCHEMAS");
#endif
    /* walker over an existing tree */
    xmlDocPtr d = xmlReadMemory(src, sizeof(src) - 1, "r.xml", NULL, 0);
    rd = xmlReaderWalker(d);
    int elems = 0;
    while (xmlTextReaderRead(rd) == 1) elems += xmlTextReaderNodeType(rd) == XML_READER_TYPE_ELEMENT;
    CHECK("cov_reader-6.1 walker sees all elements", elems == 5);   /* round 1: was 6, miscounted */
    xmlFreeTextReader(rd);
    xmlFreeDoc(d);
    /* malformed input */
    rd = xmlReaderForMemory("<a><b></a>", 10, "bad.xml", NULL, 0);
    int rc; while ((rc = xmlTextReaderRead(rd)) == 1) ;
    CHECK("cov_reader-7.1 malformed input reports error", rc == -1);
    xmlFreeTextReader(rd);
#else
    GEN_SKIP("cov_reader-*", "needs READER");
#endif
    GEN_DONE("gen_cov_reader");
}
