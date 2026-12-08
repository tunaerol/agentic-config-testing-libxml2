/* Coverage round: valid.c (69%). DTD validation of documents that break one
 * validity constraint each. Oracle: the validity constraints (VC) of XML 1.0,
 * Fifth Edition; each case names the VC it violates. */
#include "gen_common.h"
#ifdef LIBXML_VALID_ENABLED
#include <libxml/valid.h>

static const char dtd[] =
"<!DOCTYPE r [\n"
"<!ELEMENT r (head, (a | b)*, c?, mixed?, e*)>\n"
"<!ELEMENT head EMPTY>\n<!ELEMENT a (#PCDATA)>\n<!ELEMENT b ANY>\n<!ELEMENT c (a+, b?)>\n"
"<!ELEMENT mixed (#PCDATA | a | b)*>\n<!ELEMENT e EMPTY>\n"
"<!ATTLIST r version CDATA #FIXED '1' lang NMTOKEN #IMPLIED>\n"
"<!ATTLIST head id ID #REQUIRED refs IDREFS #IMPLIED kind (x|y|z) 'x'>\n"
"<!ATTLIST a ref IDREF #IMPLIED pic ENTITY #IMPLIED fmt NOTATION (gif|png) #IMPLIED>\n"
"<!ATTLIST e id ID #IMPLIED toks NMTOKENS #IMPLIED>\n"
"<!NOTATION gif SYSTEM 'image/gif'>\n<!NOTATION png SYSTEM 'image/png'>\n"
"<!ENTITY logo SYSTEM 'logo.gif' NDATA gif>\n<!ENTITY txt 'text'>\n"
"]>\n";

static int nerr;
static void count_err(void *data, const xmlError *e) { (void) data; (void) e; nerr++; }
static void vc(const char *name, const char *body, int valid) {
    char buf[4096];
    snprintf(buf, sizeof(buf), "%s%s", dtd, body);
    xmlParserCtxtPtr c = xmlNewParserCtxt();
    nerr = 0;
    xmlCtxtSetErrorHandler(c, count_err, NULL);
    xmlDocPtr d = xmlCtxtReadMemory(c, buf, (int) strlen(buf), "v.xml", NULL, XML_PARSE_DTDVALID);
    int ok = d && (valid ? (c->valid == 1 && nerr == 0) : (c->valid == 0));
    char full[200]; snprintf(full, sizeof(full), "%s is %s", name, valid ? "valid" : "invalid");
    CHECK(full, ok);
    if (d && valid) {
        /* re-validate the tree after parsing: must agree */
        xmlValidCtxtPtr v = xmlNewValidCtxt(); v->error = NULL; v->warning = NULL;
        char n2[220]; snprintf(n2, sizeof(n2), "%s re-validated on the tree", name);
        CHECK(n2, xmlValidateDocument(v, d) == 1);
        xmlFreeValidCtxt(v);
    }
    xmlFreeDoc(d); xmlFreeParserCtxt(c);
}
#endif

int main(void) {
#ifdef LIBXML_VALID_ENABLED
    gen_quiet();
    /* Revised in round 1: <b> first held an undeclared <any/>; VC Element Valid requires
     * the children of an ANY element to be declared, so the document was invalid. */
    vc("full document", "<r lang='tr'><head id='h1' refs='h1 e1' kind='z'/><a ref='h1' pic='logo' fmt='png'>t</a><b><e/>x</b>"
       "<c><a/><a/><b/></c><mixed>t<a/>u<b/></mixed><e id='e1' toks='a b'/><e/></r>", 1);
    vc("VC Element Valid: missing head", "<r><a/></r>", 0);
    vc("VC Element Valid: c needs a+", "<r><head id='h'/><c><b/></c></r>", 0);
    vc("VC Element Valid: c? after e", "<r><head id='h'/><e/><c><a/></c></r>", 0);
    vc("VC Element Valid: EMPTY with content", "<r><head id='h'>x</head></r>", 0);
    vc("VC Element Valid: mixed with undeclared child", "<r><head id='h'/><mixed><c><a/></c></mixed></r>", 0);
    vc("VC Element Valid: undeclared element", "<r><head id='h'/><zz/></r>", 0);
    vc("VC Element Valid: text in element content", "<r><head id='h'/>text</r>", 0);
    vc("VC Element Valid: whitespace in element content", "<r>\n  <head id='h'/>\n  <a/>\n</r>", 1);
    vc("VC Fixed Attribute Default", "<r version='2'><head id='h'/></r>", 0);
    vc("VC Required Attribute", "<r><head/></r>", 0);
    vc("VC Enumeration", "<r><head id='h' kind='w'/></r>", 0);
    vc("VC ID: duplicate", "<r><head id='d'/><e id='d'/></r>", 0);
    vc("VC ID: not a Name", "<r><head id='1x'/></r>", 0);
    vc("VC IDREF: no matching ID", "<r><head id='h'/><a ref='nope'/></r>", 0);
    vc("VC IDREF: IDREFS one missing", "<r><head id='h' refs='h nope'/></r>", 0);
    vc("VC Entity Name: undeclared unparsed entity", "<r><head id='h'/><a pic='nope'/></r>", 0);
    vc("VC Entity Name: parsed entity is not unparsed", "<r><head id='h'/><a pic='txt'/></r>", 0);
    vc("VC Notation Attributes: undeclared notation", "<r><head id='h'/><a fmt='jpg'/></r>", 0);
    vc("VC Name Token", "<r lang='a b'><head id='h'/></r>", 0);
    vc("VC Name Token: NMTOKENS", "<r><head id='h'/><e toks='a b c'/></r>", 1);
    vc("VC Attribute Value Type: undeclared attribute", "<r><head id='h' extra='1'/></r>", 0);
    vc("VC Root Element Type", "<head id='h'/>", 0);
    vc("entity reference in content", "<r><head id='h'/><a>&txt;</a></r>", 1);

    /* API helpers of valid.h */
    char buf[4096];
    snprintf(buf, sizeof(buf), "%s<r><head id='h'/><a/></r>", dtd);
    xmlDocPtr d = xmlReadMemory(buf, (int) strlen(buf), "v.xml", NULL, 0);
    xmlNodePtr root = xmlDocGetRootElement(d);
    xmlElementPtr er = xmlGetDtdElementDesc(d->intSubset, BAD_CAST "r");
    CHECK("api-1 element declaration found", er && er->etype == XML_ELEMENT_TYPE_ELEMENT);
    char cm[500] = {0};
    xmlSnprintfElementContent(cm, sizeof(cm), er->content, 1);
    CHECK("api-2 content model printed", strcmp(cm, "(head , (a | b)* , c? , mixed? , e*)") == 0);
    if (strcmp(cm, "(head , (a | b)* , c? , mixed? , e*)")) printf("     model '%s'\n", cm);
    xmlAttributePtr ad = xmlGetDtdAttrDesc(d->intSubset, BAD_CAST "head", BAD_CAST "kind");
    CHECK("api-3 attribute declaration", ad && ad->atype == XML_ATTRIBUTE_ENUMERATION && strcmp((char *) ad->defaultValue, "x") == 0);
    CHECK("api-4 notation lookup", xmlGetDtdNotationDesc(d->intSubset, BAD_CAST "gif") != NULL);
    CHECK("api-5 ID lookup", xmlGetID(d, BAD_CAST "h") != NULL && xmlIsID(d, xmlFirstElementChild(root),
          xmlHasProp(xmlFirstElementChild(root), BAD_CAST "id")) == 1);
    const xmlChar *elems[50];
    int n = xmlValidGetValidElements(xmlFirstElementChild(root), NULL, elems, 50);
    int has_a = 0, has_c = 0;
    for (int i = 0; i < n; i++) { has_a |= !strcmp((char *) elems[i], "a"); has_c |= !strcmp((char *) elems[i], "c"); }
    CHECK("api-6 valid elements after head include a and c", n > 0 && has_a && has_c);
    xmlValidCtxtPtr v = xmlNewValidCtxt(); v->error = NULL; v->warning = NULL;
    CHECK("api-7 validate one element (r is complete)", xmlValidateOneElement(v, d, root) == 1);
    CHECK("api-8 validate DTD declarations", xmlValidateDtdFinal(v, d) == 1);
    CHECK("api-9 attribute value type check", xmlValidateAttributeValue(XML_ATTRIBUTE_NMTOKEN, BAD_CAST "ok-1") == 1 &&
          xmlValidateAttributeValue(XML_ATTRIBUTE_NMTOKEN, BAD_CAST "not ok") == 0);
    xmlFreeValidCtxt(v);
    xmlFreeDoc(d);
#else
    GEN_SKIP("cov_valid-*", "needs VALID");
#endif
    GEN_DONE("gen_cov_valid");
}
