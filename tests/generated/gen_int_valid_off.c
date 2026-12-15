/* Round 3, option interaction: VALID x parser options x ID handling.
 *
 * Runs in EVERY configuration. It asks for DTD validation through the
 * public parser options, which exist whether or not libxml2 was built with
 * VALID, and checks what the caller is told.
 *
 * Oracle: parser.h ("XML_PARSE_DTDVALID: Enable DTD validation"),
 * parser.h xmlParserCtxt.valid ("is the document valid"), tree.h/valid.h
 * (xmlGetID, xmlIsID), xmlversion.h (xmlHasFeature).
 */
#include "gen_common.h"
#include <libxml/valid.h>
#include <libxml/parserInternals.h>

static const char *INVALID =
    "<!DOCTYPE r [\n"
    "<!ELEMENT r (a)*>\n"
    "<!ELEMENT a EMPTY>\n"
    "<!ATTLIST a id ID #REQUIRED ref IDREF #IMPLIED kind (x|y) 'x'>\n"
    "]>\n"
    "<r><a id='a1' ref='nowhere'/><b/></r>";   /* <b> undeclared, dangling IDREF */

static const char *VALID_DOC =
    "<!DOCTYPE r [\n"
    "<!ELEMENT r (a)*>\n"
    "<!ELEMENT a EMPTY>\n"
    "<!ATTLIST a id ID #REQUIRED ref IDREF #IMPLIED kind (x|y) 'x'>\n"
    "]>\n"
    "<r><a id='a1'/><a id='a2' ref='a1'/></r>";

int main(void) {
    gen_quiet();
    int has_valid = xmlHasFeature(XML_WITH_VALID);
#ifdef LIBXML_VALID_ENABLED
    CHECK("valid_off-1.0 xmlHasFeature(VALID) matches the build", has_valid == 1);
#else
    CHECK("valid_off-1.0 xmlHasFeature(VALID) matches the build", has_valid == 0);
#endif

    /* 1.1 / 1.2: an invalid document parsed with XML_PARSE_DTDVALID.
     * Documented: the context's 'valid' flag says whether the document is valid.
     * If DTD validation is not available, the caller should not be told "valid". */
    xmlParserCtxtPtr ctxt = xmlNewParserCtxt();
    xmlDocPtr d = xmlCtxtReadMemory(ctxt, INVALID, (int) strlen(INVALID), "inv.xml", NULL,
                                    XML_PARSE_DTDVALID);
    CHECK("valid_off-1.1 invalid doc is still well-formed and parsed", d != NULL);
    CHECK("valid_off-1.2 XML_PARSE_DTDVALID does not report an invalid doc as valid",
          ctxt->valid == 0);
    xmlFreeDoc(d);
    xmlFreeParserCtxt(ctxt);

    /* 1.3: a valid document with DTDVALID stays valid in every build. */
    ctxt = xmlNewParserCtxt();
    d = xmlCtxtReadMemory(ctxt, VALID_DOC, (int) strlen(VALID_DOC), "ok.xml", NULL, XML_PARSE_DTDVALID);
    CHECK("valid_off-1.3 valid doc with DTDVALID: valid flag set", d != NULL && ctxt->valid == 1);

    /* 2.x: ID registration from the DTD does not need DTD validation
     * (SAX2.c registers IDs itself when not validating). */
    if (d) {
        xmlAttrPtr a1 = xmlGetID(d, BAD_CAST "a1");
        CHECK("valid_off-2.0 DTD-declared ID registered (xmlGetID)", a1 != NULL);
        CHECK("valid_off-2.1 xmlGetID returns the id attribute of the first <a>",
              a1 && a1->parent && xmlStrEqual(a1->parent->name, BAD_CAST "a"));
        xmlNodePtr second = xmlDocGetRootElement(d)->children->next;
        xmlAttrPtr ref = second ? xmlHasProp(second, BAD_CAST "ref") : NULL;
        CHECK("valid_off-2.2 IDREF attribute recognised (xmlIsRef)",
              ref && xmlIsRef(d, second, ref) == 1);
    }
    xmlFreeDoc(d);
    xmlFreeParserCtxt(ctxt);

    /* 3.x: default attributes from the DTD (XML_PARSE_DTDATTR) in every build. */
    d = xmlReadMemory(VALID_DOC, (int) strlen(VALID_DOC), "ok.xml", NULL, XML_PARSE_DTDATTR);
    xmlNodePtr a = d ? xmlDocGetRootElement(d)->children : NULL;
    xmlChar *kind = a ? xmlGetProp(a, BAD_CAST "kind") : NULL;
    CHECK("valid_off-3.0 DTDATTR adds the default value kind='x'", kind && xmlStrEqual(kind, BAD_CAST "x"));
    xmlFree(kind);
    xmlFreeDoc(d);

    /* 3.1: xml:id is an ID in every build (xml:id Recommendation). */
    d = xmlReadMemory("<r><e xml:id='k'/></r>", 22, "x.xml", NULL, 0);
    CHECK("valid_off-3.1 xml:id registered as ID", d && xmlGetID(d, BAD_CAST "k") != NULL);
    xmlFreeDoc(d);

#ifdef LIBXML_VALID_ENABLED
    /* 4.x: with VALID the full document validation agrees with the parser flag. */
    d = xmlReadMemory(INVALID, (int) strlen(INVALID), "inv.xml", NULL, 0);
    xmlValidCtxtPtr v = xmlNewValidCtxt();
    CHECK("valid_off-4.0 xmlValidateDocument rejects the invalid doc", d && xmlValidateDocument(v, d) == 0);
    xmlFreeValidCtxt(v);
    xmlFreeDoc(d);
#else
    GEN_SKIP("valid_off-4.0", "needs VALID");
#endif
    GEN_DONE("gen_int_valid_off");
}
