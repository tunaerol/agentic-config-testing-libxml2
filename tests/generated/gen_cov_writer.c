/* Coverage round: xmlwriter.c (22% of its lines run by libxml2's own tests).
 * Oracle: what the writer produces must be well-formed and parse back to the
 * same content (checked with the tree API), plus documented escaping rules
 * (XML 1.0 2.4: '<' and '&' must be escaped in text, '"' in attribute values). */
#include "gen_common.h"
#ifdef LIBXML_WRITER_ENABLED
#include <libxml/xmlwriter.h>
#include <libxml/xmlsave.h>

static xmlDocPtr reparse(xmlBufferPtr b, int opts) {
    return xmlReadMemory((const char *) xmlBufferContent(b), xmlBufferLength(b), "w.xml", NULL, opts);
}
static int has(xmlBufferPtr b, const char *s) { return strstr((const char *) xmlBufferContent(b), s) != NULL; }
static xmlChar *attr(xmlNodePtr n, const char *name) { return xmlGetProp(n, BAD_CAST name); }
static int streq_free(xmlChar *s, const char *want) { int r = s && strcmp((char *) s, want) == 0; xmlFree(s); return r; }
#endif

int main(void) {
#ifdef LIBXML_WRITER_ENABLED
    gen_quiet();
    /* 1. memory writer: every node kind */
    xmlBufferPtr b = xmlBufferCreate();
    xmlTextWriterPtr w = xmlNewTextWriterMemory(b, 0);
    int rc = 0;
    rc |= xmlTextWriterSetIndent(w, 1) < 0;
    rc |= xmlTextWriterSetIndentString(w, BAD_CAST "  ") < 0;
    rc |= xmlTextWriterStartDocument(w, "1.0", "UTF-8", "yes") < 0;
    rc |= xmlTextWriterStartDTD(w, BAD_CAST "root", NULL, NULL) < 0;
    rc |= xmlTextWriterWriteDTDElement(w, BAD_CAST "root", BAD_CAST "ANY") < 0;
    rc |= xmlTextWriterStartDTDAttlist(w, BAD_CAST "root") < 0;
    rc |= xmlTextWriterWriteString(w, BAD_CAST "mode CDATA 'x'") < 0;
    rc |= xmlTextWriterEndDTDAttlist(w) < 0;
    rc |= xmlTextWriterWriteDTDInternalEntity(w, 0, BAD_CAST "greet", BAD_CAST "hello") < 0;
    rc |= xmlTextWriterWriteDTDInternalEntity(w, 1, BAD_CAST "pe", BAD_CAST "unused") < 0;
    rc |= xmlTextWriterWriteDTDExternalEntity(w, 0, BAD_CAST "ext", NULL, BAD_CAST "ext.xml", NULL) < 0;
    rc |= xmlTextWriterWriteDTDNotation(w, BAD_CAST "gif", NULL, BAD_CAST "image/gif") < 0;
    rc |= xmlTextWriterEndDTD(w) < 0;
    rc |= xmlTextWriterWriteComment(w, BAD_CAST "top comment") < 0;
    rc |= xmlTextWriterStartElement(w, BAD_CAST "root") < 0;
    rc |= xmlTextWriterWriteAttribute(w, BAD_CAST "q", BAD_CAST "a\"b<c&d") < 0;
    rc |= xmlTextWriterWriteFormatAttribute(w, BAD_CAST "n", "%d-%s", 42, "x") < 0;
    rc |= xmlTextWriterStartElementNS(w, BAD_CAST "p", BAD_CAST "item", BAD_CAST "urn:p") < 0;
    rc |= xmlTextWriterWriteAttributeNS(w, BAD_CAST "p", BAD_CAST "k", NULL, BAD_CAST "v") < 0;
    rc |= xmlTextWriterWriteString(w, BAD_CAST "1 < 2 & 3 > 2") < 0;
    rc |= xmlTextWriterEndElement(w) < 0;
    rc |= xmlTextWriterWriteElement(w, BAD_CAST "plain", BAD_CAST "text") < 0;
    rc |= xmlTextWriterWriteFormatElement(w, BAD_CAST "num", "%05.1f", 3.14159) < 0;
    rc |= xmlTextWriterWriteElementNS(w, BAD_CAST "q", BAD_CAST "e", BAD_CAST "urn:q", BAD_CAST "ns") < 0;
    rc |= xmlTextWriterStartElement(w, BAD_CAST "empty") < 0;
    rc |= xmlTextWriterEndElement(w) < 0;
    rc |= xmlTextWriterStartElement(w, BAD_CAST "full") < 0;
    rc |= xmlTextWriterFullEndElement(w) < 0;
    rc |= xmlTextWriterWriteCDATA(w, BAD_CAST "<raw & stuff>") < 0;
    rc |= xmlTextWriterWritePI(w, BAD_CAST "target", BAD_CAST "data here") < 0;
    rc |= xmlTextWriterStartElement(w, BAD_CAST "b64") < 0;
    rc |= xmlTextWriterWriteBase64(w, "Hello, world", 0, 12) < 0;
    rc |= xmlTextWriterEndElement(w) < 0;
    rc |= xmlTextWriterStartElement(w, BAD_CAST "hex") < 0;
    rc |= xmlTextWriterWriteBinHex(w, "\x01\xab\xff", 0, 3) < 0;
    rc |= xmlTextWriterEndElement(w) < 0;
    rc |= xmlTextWriterStartElement(w, BAD_CAST "rawp") < 0;
    rc |= xmlTextWriterWriteRaw(w, BAD_CAST "<i>raw</i>") < 0;
    rc |= xmlTextWriterWriteFormatRaw(w, "<j>%d</j>", 7) < 0;
    rc |= xmlTextWriterEndElement(w) < 0;
    rc |= xmlTextWriterStartComment(w) < 0;
    rc |= xmlTextWriterWriteFormatString(w, "c%d", 2) < 0;
    rc |= xmlTextWriterEndComment(w) < 0;
    rc |= xmlTextWriterWriteFormatComment(w, "fc%d", 3) < 0;
    rc |= xmlTextWriterWriteFormatCDATA(w, "cd%d", 4) < 0;
    rc |= xmlTextWriterWriteFormatPI(w, BAD_CAST "fpi", "v%d", 5) < 0;
    rc |= xmlTextWriterEndDocument(w) < 0;    /* closes root */
    xmlFreeTextWriter(w);
    CHECK("cov_writer-1.0 all calls succeed", rc == 0);
    CHECK("cov_writer-1.1 XML declaration with standalone", has(b, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"));
    CHECK("cov_writer-1.2 '<' and '&' escaped in text", has(b, "1 &lt; 2 &amp; 3 &gt; 2"));
    CHECK("cov_writer-1.3 quote escaped in attribute", has(b, "a&quot;b&lt;c&amp;d"));
    CHECK("cov_writer-1.4 empty element self-closed", has(b, "<empty/>"));
    CHECK("cov_writer-1.5 FullEndElement writes end tag", has(b, "<full></full>"));
    CHECK("cov_writer-1.6 CDATA not escaped", has(b, "<![CDATA[<raw & stuff>]]>"));
    CHECK("cov_writer-1.7 base64 (RFC 4648)", has(b, "SGVsbG8sIHdvcmxk"));
    CHECK("cov_writer-1.8 binhex upper-case hex", has(b, "01ABFF"));
    CHECK("cov_writer-1.9 raw written verbatim", has(b, "<i>raw</i><j>7</j>"));
    CHECK("cov_writer-1.10 format element", has(b, "<num>003.1</num>"));
    CHECK("cov_writer-1.11 indentation", has(b, "\n  <plain>text</plain>"));

    xmlDocPtr d = reparse(b, XML_PARSE_DTDATTR);
    CHECK("cov_writer-2.0 output is well-formed", d != NULL);
    if (d) {
        xmlNodePtr r = xmlDocGetRootElement(d);
        CHECK("cov_writer-2.1 attribute round-trips", streq_free(attr(r, "q"), "a\"b<c&d"));
        CHECK("cov_writer-2.2 format attribute", streq_free(attr(r, "n"), "42-x"));
        CHECK("cov_writer-2.3 DTD default attribute applied", streq_free(attr(r, "mode"), "x"));
        xmlNodePtr it = xmlFirstElementChild(r);
        CHECK("cov_writer-2.4 namespaced element", it && it->ns && strcmp((char *) it->ns->href, "urn:p") == 0);
        CHECK("cov_writer-2.5 text round-trips", streq_free(xmlNodeGetContent(it), "1 < 2 & 3 > 2"));
        CHECK("cov_writer-2.6 entity declared", xmlGetDocEntity(d, BAD_CAST "greet") != NULL);
        CHECK("cov_writer-2.7 standalone recorded", d->standalone == 1);
        xmlFreeDoc(d);
    }
    xmlBufferFree(b);

    /* 2. tree writer: builds nodes directly into a document */
    xmlDocPtr td = xmlNewDoc(BAD_CAST "1.0");
    xmlNodePtr troot = xmlNewDocNode(td, NULL, BAD_CAST "t", NULL);
    xmlDocSetRootElement(td, troot);
    w = xmlNewTextWriterTree(td, troot, 0);
    xmlTextWriterStartElement(w, BAD_CAST "a");
    xmlTextWriterWriteAttribute(w, BAD_CAST "x", BAD_CAST "1");
    xmlTextWriterWriteString(w, BAD_CAST "in tree");
    xmlTextWriterEndElement(w);
    xmlTextWriterWriteComment(w, BAD_CAST "c");
    xmlFreeTextWriter(w);
    xmlNodePtr a = xmlFirstElementChild(troot);
    CHECK("cov_writer-3.1 tree writer added element", a && strcmp((char *) a->name, "a") == 0);
    CHECK("cov_writer-3.2 tree writer content", a && streq_free(xmlNodeGetContent(a), "in tree"));
    CHECK("cov_writer-3.3 tree writer attribute", a && streq_free(attr(a, "x"), "1"));
    xmlFreeDoc(td);

    /* 3. doc writer and file writer */
    xmlDocPtr nd = NULL;
    w = xmlNewTextWriterDoc(&nd, 0);
    xmlTextWriterStartDocument(w, NULL, NULL, NULL);
    xmlTextWriterWriteElement(w, BAD_CAST "solo", BAD_CAST "1");
    xmlTextWriterEndDocument(w);
    xmlFreeTextWriter(w);
    CHECK("cov_writer-4.1 doc writer creates a document", nd && streq_free(xmlNodeGetContent(xmlDocGetRootElement(nd)), "1"));
    xmlFreeDoc(nd);

    w = xmlNewTextWriterFilename("wout.xml", 0);
    xmlTextWriterSetQuoteChar(w, '\'');
    xmlTextWriterStartDocument(w, NULL, "ISO-8859-1", NULL);
    xmlTextWriterStartElement(w, BAD_CAST "f");
    xmlTextWriterWriteAttribute(w, BAD_CAST "v", BAD_CAST "caf\xc3\xa9");
    xmlTextWriterWriteString(w, BAD_CAST "\xe2\x82\xac");   /* euro sign, not in Latin-1 */
    xmlTextWriterEndDocument(w);
    xmlFreeTextWriter(w);
    xmlDocPtr fd = xmlReadFile("wout.xml", NULL, 0);
    CHECK("cov_writer-5.1 Latin-1 file parses back", fd != NULL);
    if (fd) {
        xmlNodePtr f = xmlDocGetRootElement(fd);
        CHECK("cov_writer-5.2 attribute transcoded", streq_free(attr(f, "v"), "caf\xc3\xa9"));
        CHECK("cov_writer-5.3 unrepresentable char kept (char reference)", streq_free(xmlNodeGetContent(f), "\xe2\x82\xac"));
        xmlFreeDoc(fd);
    }
    FILE *fp = fopen("wout.xml", "rb"); char head[200] = {0};
    if (fp) { fread(head, 1, sizeof(head) - 1, fp); fclose(fp); }
    CHECK("cov_writer-5.4 single quote char used", strstr(head, "encoding='ISO-8859-1'") != NULL);
    CHECK("cov_writer-5.5 euro written as character reference", strstr(head, "&#8364;") != NULL);
    remove("wout.xml");

    /* 4. misuse is rejected: end element without start */
    b = xmlBufferCreate();
    w = xmlNewTextWriterMemory(b, 0);
    CHECK("cov_writer-6.1 EndElement without StartElement fails", xmlTextWriterEndElement(w) < 0);
    /* CHARACTERIZATION. Revised in round 1: the first version expected -1, but
     * xmlTextWriterEndDTD loops over open DTD parts and, with none open, writes nothing
     * and returns 0 (xmlwriter.c). Documented only as "bytes written or -1". */
    CHECK("cov_writer-6.2 EndDTD without StartDTD writes nothing", xmlTextWriterEndDTD(w) == 0 && xmlBufferLength(b) == 0);
    xmlFreeTextWriter(w); xmlBufferFree(b);
#else
    GEN_SKIP("cov_writer-*", "needs WRITER");
#endif
    GEN_DONE("gen_cov_writer");
}
