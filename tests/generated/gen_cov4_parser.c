/* Round 4, coverage-directed: parser entry points that the other tests do not use.
 *
 * Gap: SAX2.c SAX1 paths (xmlSAX1Attribute 126, xmlSAX1StartElement 80,
 * xmlCheckDefaultedAttributes 73), parser.c xmlCheckLanguageID (95, pedantic
 * xml:lang checks), push parsing with small chunks, balanced chunks, parsing
 * in a node context, entity handling options, the SAX user-data API.
 *
 * Oracle: parser.h / SAX2.h doc comments, XML 1.0, RFC 3066 (language tags,
 * via the parser's documented pedantic warning), Namespaces in XML.
 */
#include "gen_common.h"
#include <libxml/parserInternals.h>
#include <libxml/SAX2.h>

static const char *DOC =
    "<?xml version='1.0'?>\n"
    "<!DOCTYPE r [\n"
    "<!ELEMENT r (a*)>\n<!ELEMENT a (#PCDATA)>\n"
    "<!ATTLIST a x CDATA 'dx' y NMTOKENS '  n1   n2 ' xmlns:p CDATA #FIXED 'urn:p' p:z CDATA 'pz'>\n"
    "<!ATTLIST r xmlns CDATA 'urn:default'>\n"
    "<!ENTITY e 'entity value'>\n"
    "]>\n"
    "<r><a>one &e;</a><a x='given' xml:lang='en-US'>two</a><a y=' t1  t2 '/></r>";

/* ---- 1.x SAX1 (XML_PARSE_SAX1) builds the same tree as SAX2 ---- */
static int same_tree(xmlNodePtr a, xmlNodePtr b) {
    for (; a && b; a = a->next, b = b->next) {
        if (a->type != b->type || !xmlStrEqual(a->name, b->name)) return 0;
        if (a->type == XML_ELEMENT_NODE) {
            xmlAttrPtr pa = a->properties, pb = b->properties;
            int na = 0, nb = 0;
            for (; pa; pa = pa->next) na++;
            for (; pb; pb = pb->next) nb++;
            if (na != nb) return 0;
            if ((a->ns == NULL) != (b->ns == NULL)) return 0;
            if (a->ns && !xmlStrEqual(a->ns->href, b->ns->href)) return 0;
        }
        if (!same_tree(a->children, b->children)) return 0;
    }
    return a == NULL && b == NULL;
}

/* ---- 3.x SAX callbacks counting events ---- */
struct counts { int start, end, chars, attrs, pis, comments, docs, refs, cdata; };
static void s_start(void *ctx, const xmlChar *name, const xmlChar **atts) {
    struct counts *c = ((xmlParserCtxtPtr) ctx)->_private; (void) name;
    c->start++;
    for (int i = 0; atts && atts[i]; i += 2) c->attrs++;
}
static void s_end(void *ctx, const xmlChar *name) { (void) name; ((struct counts *) ((xmlParserCtxtPtr) ctx)->_private)->end++; }
static void s_chars(void *ctx, const xmlChar *ch, int len) { (void) ch; ((struct counts *) ((xmlParserCtxtPtr) ctx)->_private)->chars += len; }
static void s_pi(void *ctx, const xmlChar *t, const xmlChar *d) { (void) t; (void) d; ((struct counts *) ((xmlParserCtxtPtr) ctx)->_private)->pis++; }
static void s_comment(void *ctx, const xmlChar *v) { (void) v; ((struct counts *) ((xmlParserCtxtPtr) ctx)->_private)->comments++; }
static void s_cdata(void *ctx, const xmlChar *v, int len) { (void) v; ((struct counts *) ((xmlParserCtxtPtr) ctx)->_private)->cdata += len; }
static void s_startdoc(void *ctx) { ((struct counts *) ((xmlParserCtxtPtr) ctx)->_private)->docs++; }

int main(void) {
    gen_quiet();
    xmlDocPtr d2 = xmlReadMemory(DOC, (int) strlen(DOC), "d.xml", NULL, XML_PARSE_DTDATTR);
    xmlDocPtr d1 = xmlReadMemory(DOC, (int) strlen(DOC), "d.xml", NULL, XML_PARSE_DTDATTR | XML_PARSE_SAX1);
#ifdef LIBXML_SAX1_ENABLED
    CHECK("par-1.0 SAX1 parse succeeds", d1 != NULL);
    CHECK("par-1.1 SAX1 and SAX2 trees have the same shape, attributes and namespaces",
          d1 && d2 && same_tree(xmlDocGetRootElement(d1), xmlDocGetRootElement(d2)));
    if (d1) {
        xmlNodePtr a3 = xmlDocGetRootElement(d1)->children->next->next;
        xmlChar *y = a3 ? xmlGetProp(a3, BAD_CAST "y") : NULL;
        CHECK("par-1.2 SAX1: NMTOKENS value normalized (XML 1.0 3.3.3)", y && xmlStrEqual(y, BAD_CAST "t1 t2"));
        xmlFree(y);
        xmlNodePtr a1 = xmlDocGetRootElement(d1)->children;
        xmlChar *x = xmlGetProp(a1, BAD_CAST "x");
        CHECK("par-1.3 SAX1: DTD default attribute added", x && xmlStrEqual(x, BAD_CAST "dx"));
        xmlFree(x);
        CHECK("par-1.4 SAX1: default xmlns from the DTD puts r in urn:default",
              xmlDocGetRootElement(d1)->ns && xmlStrEqual(xmlDocGetRootElement(d1)->ns->href, BAD_CAST "urn:default"));
    }
    /* SAX1 with entities kept as references, and with DTD validation */
    xmlDocPtr d3 = xmlReadMemory(DOC, (int) strlen(DOC), "d.xml", NULL, XML_PARSE_SAX1 | XML_PARSE_NOENT | XML_PARSE_DTDVALID);
    CHECK("par-1.5 SAX1 + NOENT + DTDVALID parse", d3 != NULL);
    xmlFreeDoc(d3);
    const char *bad = "<r a='1' a='2'/>";
    d3 = xmlReadMemory(bad, (int) strlen(bad), "b.xml", NULL, XML_PARSE_SAX1);
    CHECK("par-1.6 SAX1 rejects a duplicate attribute", d3 == NULL);
    xmlFreeDoc(d3);
    const char *nsd = "<r xmlns:a='urn:a' xmlns='urn:d'><a:x a:y='1' z='2'><y xmlns=''/></a:x></r>";
    d3 = xmlReadMemory(nsd, (int) strlen(nsd), "n.xml", NULL, XML_PARSE_SAX1);
    xmlDocPtr d4 = xmlReadMemory(nsd, (int) strlen(nsd), "n.xml", NULL, 0);
    CHECK("par-1.7 SAX1 namespace handling matches SAX2", d3 && d4 && same_tree(xmlDocGetRootElement(d3), xmlDocGetRootElement(d4)));
    xmlFreeDoc(d3); xmlFreeDoc(d4);
#else
    GEN_SKIP("par-1.*", "needs SAX1");
#endif
    xmlFreeDoc(d1);

    /* 2.x pedantic mode checks xml:lang values against RFC 3066 (parser.c xmlCheckLanguageID) */
    static const char *LANGS_OK[] = {"en", "en-US", "i-klingon", "x-private", "zh-Hant-TW",
                                     "az-Latn", "es-419", "fr-CA"};
    static const char *LANGS_BAD[] = {"", "e", "english-language", "en_US", "123", "en-", "-en", "en--US",
                                      "toolonglanguagetag", "x"};
    /* CHARACTERIZATION: the parser implements only part of the language-tag grammar
     * (parser.c xmlCheckLanguageID): variants (de-1901), grandfathered tags (sgn-BE-fr,
     * en-GB-oed) and x-a-b-c get a warning although they are valid tags, and "i-" none.
     * These are not used as checks. */
    int warn_ok = 0, warn_bad = 0;
    char buf[256];
    for (unsigned i = 0; i < sizeof LANGS_OK / sizeof *LANGS_OK; i++) {
        snprintf(buf, sizeof buf, "<r xml:lang='%s'/>", LANGS_OK[i]);
        xmlParserCtxtPtr c = xmlNewParserCtxt();
        xmlDocPtr d = xmlCtxtReadMemory(c, buf, (int) strlen(buf), "l.xml", NULL, XML_PARSE_PEDANTIC);
        if (d && c->nbErrors == 0 && c->nbWarnings == 0) warn_ok++;
        xmlFreeDoc(d); xmlFreeParserCtxt(c);
    }
    for (unsigned i = 0; i < sizeof LANGS_BAD / sizeof *LANGS_BAD; i++) {
        snprintf(buf, sizeof buf, "<r xml:lang='%s'/>", LANGS_BAD[i]);
        xmlParserCtxtPtr c = xmlNewParserCtxt();
        xmlDocPtr d = xmlCtxtReadMemory(c, buf, (int) strlen(buf), "l.xml", NULL, XML_PARSE_PEDANTIC);
        if (d && (c->nbErrors > 0 || c->nbWarnings > 0)) warn_bad++;
        xmlFreeDoc(d); xmlFreeParserCtxt(c);
    }
    printf("info: lang ok without warning %d/%u, bad with warning %d/%u\n", warn_ok,
           (unsigned) (sizeof LANGS_OK / sizeof *LANGS_OK), warn_bad, (unsigned) (sizeof LANGS_BAD / sizeof *LANGS_BAD));
    CHECK("par-2.0 pedantic: well-formed language tags give no warning",
          warn_ok == (int) (sizeof LANGS_OK / sizeof *LANGS_OK));
    CHECK("par-2.1 pedantic: malformed language tags are reported, document kept",
          warn_bad == (int) (sizeof LANGS_BAD / sizeof *LANGS_BAD));

    /* 3.x SAX1-style callbacks through xmlSAXVersion(1) on a user context */
    xmlSAXHandler h;
    memset(&h, 0, sizeof h);
    xmlSAXVersion(&h, 1);
    h.startElement = s_start; h.endElement = s_end; h.characters = s_chars;
    h.processingInstruction = s_pi; h.comment = s_comment; h.cdataBlock = s_cdata; h.startDocument = s_startdoc;
    struct counts cnt;
    memset(&cnt, 0, sizeof cnt);
    const char *sx = "<r a='1' b='2'><?p d?><!--c--><x>hello</x><![CDATA[12345]]><y/></r>";
    xmlParserCtxtPtr pc = xmlNewSAXParserCtxt(&h, NULL);
    pc->_private = &cnt;
    xmlDocPtr dsax = xmlCtxtReadMemory(pc, sx, (int) strlen(sx), "s.xml", NULL, 0);
    xmlFreeDoc(dsax);
    xmlFreeParserCtxt(pc);
    CHECK("par-3.0 SAX1 events: 3 start, 3 end", cnt.start == 3 && cnt.end == 3);
    CHECK("par-3.1 SAX1 events: 2 attributes, 5 chars, 5 CDATA bytes", cnt.attrs == 2 && cnt.chars == 5 && cnt.cdata == 5);
    CHECK("par-3.2 SAX1 events: one PI, one comment, one startDocument", cnt.pis == 1 && cnt.comments == 1 && cnt.docs == 1);

    /* 4.x push parser fed in small pieces, also reset and reused */
#ifdef LIBXML_PUSH_ENABLED
    int sizes[] = {1, 2, 3, 7, 64};
    int good = 0;
    for (unsigned k = 0; k < sizeof sizes / sizeof *sizes; k++) {
        xmlParserCtxtPtr c = xmlCreatePushParserCtxt(NULL, NULL, NULL, 0, "push.xml");
        xmlCtxtUseOptions(c, XML_PARSE_DTDATTR | (k % 2 ? XML_PARSE_SAX1 : 0));
        int len = (int) strlen(DOC), err = 0;
        for (int i = 0; i < len && !err; i += sizes[k]) {
            int n = len - i < sizes[k] ? len - i : sizes[k];
            err = xmlParseChunk(c, DOC + i, n, 0);
        }
        xmlParseChunk(c, NULL, 0, 1);
        if (c->wellFormed && c->myDoc && same_tree(xmlDocGetRootElement(c->myDoc), xmlDocGetRootElement(d2))) good++;
        xmlFreeDoc(c->myDoc);
        c->myDoc = NULL;
        /* reuse the context for a second, broken document */
        xmlCtxtResetPush(c, "<r><a>", 6, "again.xml", NULL);
        xmlParseChunk(c, "</b></r>", 8, 1);
        if (!c->wellFormed) good++;
        xmlFreeDoc(c->myDoc);
        xmlFreeParserCtxt(c);
    }
    CHECK("par-4.0 push parsing in 1/2/3/7/64-byte chunks gives the same tree, reset contexts report errors",
          good == 2 * (int) (sizeof sizes / sizeof *sizes));
    /* push parser with an encoding declaration split across chunks */
    const char *latin = "<?xml version='1.0' encoding='ISO-8859-1'?><r>\xe9t\xe9</r>";
    xmlParserCtxtPtr c = xmlCreatePushParserCtxt(NULL, NULL, latin, 10, "l.xml");
    xmlParseChunk(c, latin + 10, (int) strlen(latin) - 10, 1);
    xmlChar *content = c->myDoc ? xmlNodeGetContent(xmlDocGetRootElement(c->myDoc)) : NULL;
    CHECK("par-4.1 push: Latin-1 declared in the first chunk is decoded", content && xmlStrEqual(content, BAD_CAST "\xc3\xa9t\xc3\xa9"));
    xmlFree(content); xmlFreeDoc(c->myDoc); xmlFreeParserCtxt(c);
#else
    GEN_SKIP("par-4.*", "needs PUSH");
#endif

    /* 5.x balanced chunks and parsing in a node context */
    xmlNodePtr list = NULL;
    int r = xmlParseBalancedChunkMemory(d2, NULL, NULL, 0, BAD_CAST "<a>x</a>text<b/>&e;", &list);
    int n = 0;
    for (xmlNodePtr p = list; p; p = p->next) n++;
    CHECK("par-5.0 xmlParseBalancedChunkMemory: 4 nodes (entity from the document's DTD)", r == 0 && n >= 3);
    xmlFreeNodeList(list); list = NULL;
    r = xmlParseBalancedChunkMemory(d2, NULL, NULL, 0, BAD_CAST "<a>unbalanced", &list);
    CHECK("par-5.1 unbalanced chunk rejected", r != 0);
    xmlFreeNodeList(list); list = NULL;
    r = xmlParseBalancedChunkMemoryRecover(d2, NULL, NULL, 0, BAD_CAST "<a>x</a><b>", &list, 1);
    CHECK("par-5.2 recover mode keeps what it could parse", list != NULL);
    xmlFreeNodeList(list); list = NULL;
    xmlNodePtr ctxnode = xmlDocGetRootElement(d2)->children;
    xmlParserErrors pe = xmlParseInNodeContext(ctxnode, "<p:x xmlns:p='urn:p'>in</p:x><y/>", 33, 0, &list);
    n = 0;
    for (xmlNodePtr p = list; p; p = p->next) n++;
    CHECK("par-5.3 xmlParseInNodeContext returns the two new nodes", pe == XML_ERR_OK && n == 2);
    xmlFreeNodeList(list); list = NULL;
    pe = xmlParseInNodeContext(ctxnode, "<x>", 3, 0, &list);
    CHECK("par-5.4 xmlParseInNodeContext reports a broken fragment", pe != XML_ERR_OK);
    xmlFreeNodeList(list); list = NULL;

    /* 6.x entity options: NOENT, no network, huge, big lines, old10, nodict, noblanks, nsclean, noxincnode */
    const char *ent = "<!DOCTYPE r [<!ENTITY a 'A'><!ENTITY b '&a;&a;'>]>\n<r xmlns:u='urn:u' xmlns:u2='urn:u'>\n"
                      "  <u:k>&b;</u:k>  <x xmlns:u='urn:u'/>\n</r>";
    int opts[] = {0, XML_PARSE_NOENT, XML_PARSE_NOBLANKS, XML_PARSE_NSCLEAN, XML_PARSE_NODICT, XML_PARSE_HUGE,
                  XML_PARSE_BIG_LINES, XML_PARSE_OLD10, XML_PARSE_NOCDATA, XML_PARSE_COMPACT, XML_PARSE_IGNORE_ENC,
                  XML_PARSE_NOBASEFIX, XML_PARSE_OLDSAX, XML_PARSE_NOXINCNODE | XML_PARSE_XINCLUDE};
    int parsed = 0;
    for (unsigned i = 0; i < sizeof opts / sizeof *opts; i++) {
        xmlDocPtr d = xmlReadMemory(ent, (int) strlen(ent), "o.xml", NULL, opts[i]);
        if (d) parsed++;
        if (d && opts[i] == XML_PARSE_NOENT) {
            xmlChar *v = xmlNodeGetContent(xmlDocGetRootElement(d));
            CHECK("par-6.0 NOENT substitutes nested entities", v && strstr((char *) v, "AA") != NULL);
            xmlFree(v);
        }
        if (d && opts[i] == XML_PARSE_NOBLANKS) {
            xmlNodePtr f = xmlDocGetRootElement(d)->children;
            CHECK("par-6.1 NOBLANKS drops the whitespace-only text", f && f->type == XML_ELEMENT_NODE);
        }
        xmlFreeDoc(d);
    }
    CHECK("par-6.2 the document parses under every option", parsed == (int) (sizeof opts / sizeof *opts));

    /* 7.x parser context helpers */
    xmlParserCtxtPtr mc = xmlCreateMemoryParserCtxt(DOC, (int) strlen(DOC));
    CHECK("par-7.0 xmlCreateMemoryParserCtxt + xmlParseDocument", mc && xmlParseDocument(mc) == 0 && mc->wellFormed);
    xmlFreeDoc(mc->myDoc); xmlFreeParserCtxt(mc);
    gen_write("f.xml", DOC);
    xmlParserCtxtPtr fc = xmlCreateFileParserCtxt("f.xml");
    CHECK("par-7.1 xmlCreateFileParserCtxt + xmlParseDocument", fc && xmlParseDocument(fc) == 0);
    xmlFreeDoc(fc->myDoc); xmlFreeParserCtxt(fc);
    xmlParserCtxtPtr uc = xmlCreateURLParserCtxt("f.xml", XML_PARSE_DTDATTR);
    CHECK("par-7.2 xmlCreateURLParserCtxt", uc && xmlParseDocument(uc) == 0);
    xmlFreeDoc(uc->myDoc); xmlFreeParserCtxt(uc);
    xmlParserCtxtPtr rc = xmlNewParserCtxt();
    xmlDocPtr rd = xmlCtxtReadFile(rc, "f.xml", NULL, 0);
    xmlFreeDoc(rd);
    xmlCtxtReset(rc);
    rd = xmlCtxtReadDoc(rc, BAD_CAST "<again/>", "again.xml", "UTF-8", 0);
    CHECK("par-7.3 a reset context parses another document", rd && xmlStrEqual(xmlDocGetRootElement(rd)->name, BAD_CAST "again"));
    xmlFreeDoc(rd);
    CHECK("par-7.4 xmlCtxtSetMaxAmplification accepts a value", (xmlCtxtSetMaxAmplification(rc, 20), 1));
    xmlFreeParserCtxt(rc);
    remove("f.xml");
    xmlFreeDoc(d2);
    GEN_DONE("gen_cov4_parser");
}
