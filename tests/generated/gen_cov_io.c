/* Coverage round: xmlsave.c (69%), uri.c (71%), encoding.c (68%), debugXML.c (32%).
 * Oracle: RFC 3986 (reference resolution examples, section 5.4), XML 1.0 4.3.3 (encoding
 * declarations, byte order marks), xmlsave.h option descriptions. */
#include "gen_common.h"
#include <libxml/xmlsave.h>
#include <libxml/uri.h>
#include <libxml/encoding.h>
#ifdef LIBXML_DEBUG_ENABLED
#include <libxml/debugXML.h>
#endif

static int streq_free(xmlChar *s, const char *want) { int r = s && strcmp((char *) s, want) == 0; if (!r) printf("     got '%s'\n", s ? (char *) s : "(null)"); xmlFree(s); return r; }
static char out[4096];
static int save(xmlDocPtr d, const char *enc, int opts) {
    xmlBufferPtr b = xmlBufferCreate();
    xmlSaveCtxtPtr c = xmlSaveToBuffer(b, enc, opts);
    xmlSaveDoc(c, d);
    int rc = xmlSaveClose(c);
    snprintf(out, sizeof(out), "%s", (char *) xmlBufferContent(b));
    xmlBufferFree(b);
    return rc;
}

int main(void) {
    gen_quiet();
    /* 1. RFC 3986 5.4.1 normal examples, base http://a/b/c/d;p?q */
    const char *base = "http://a/b/c/d;p?q";
    const char *ex[][2] = {
        {"g:h", "g:h"}, {"g", "http://a/b/c/g"}, {"./g", "http://a/b/c/g"}, {"g/", "http://a/b/c/g/"},
        {"/g", "http://a/g"}, {"//g", "http://g"}, {"?y", "http://a/b/c/d;p?y"}, {"g?y", "http://a/b/c/g?y"},
        {"#s", "http://a/b/c/d;p?q#s"}, {"g#s", "http://a/b/c/g#s"}, {";x", "http://a/b/c/;x"},
        {"", "http://a/b/c/d;p?q"}, {".", "http://a/b/c/"}, {"..", "http://a/b/"}, {"../g", "http://a/b/g"},
        {"../..", "http://a/"}, {"../../g", "http://a/g"},
        /* abnormal examples. Revised in round 1: the first version used RFC 3986 5.4.2
         * ("http://a/g" for both). xmlBuildURI is documented as RFC 2396 5.2 (uri.c), and
         * RFC 2396 Appendix C.2 gives these results: */
        {"../../../g", "http://a/../g"}, {"/./g", "http://a/./g"}, {"g.", "http://a/b/c/g."}, {"g/../h", "http://a/b/c/h"},
        {"g;x=1/../y", "http://a/b/c/y"},
    };
    for (unsigned i = 0; i < sizeof(ex) / sizeof(ex[0]); i++) {
        char name[160]; snprintf(name, sizeof(name), "uri-%u resolve '%s'", i + 1, ex[i][0]);
        CHECK(name, streq_free(xmlBuildURI(BAD_CAST ex[i][0], BAD_CAST base), ex[i][1]));
    }
    xmlURIPtr u = xmlParseURI("https://user:pw@host.example:8443/p/a%20th?x=1&y=2#frag");
    CHECK("uri-p1 parse components", u && strcmp(u->scheme, "https") == 0 && strcmp(u->server, "host.example") == 0 &&
          u->port == 8443 && strcmp(u->user, "user:pw") == 0 && strcmp(u->path, "/p/a th") == 0 &&
          strcmp(u->query_raw, "x=1&y=2") == 0 && strcmp(u->fragment, "frag") == 0);
    CHECK("uri-p2 save round-trip", streq_free(xmlSaveUri(u), "https://user:pw@host.example:8443/p/a%20th?x=1&y=2#frag"));
    xmlFreeURI(u);
    CHECK("uri-p3 invalid URI", xmlParseURI("http://a b/") == NULL);
    CHECK("uri-p4 relative URI", streq_free(xmlBuildRelativeURI(BAD_CAST "http://a/b/c/x.xml", BAD_CAST "http://a/b/d/y.xml"), "../c/x.xml"));
    CHECK("uri-p5 escape", streq_free(xmlURIEscapeStr(BAD_CAST "a b/c?d", BAD_CAST "/"), "a%20b/c%3Fd"));
    char *un = xmlURIUnescapeString("a%20b%2Fc", 0, NULL);
    CHECK("uri-p6 unescape", un && strcmp(un, "a b/c") == 0); xmlFree(un);
    char path[] = "/a/./b/../c//d";
    xmlNormalizeURIPath(path);
    CHECK("uri-p7 normalize path", strcmp(path, "/a/c//d") == 0 || strcmp(path, "/a/c/d") == 0);
    /* CHARACTERIZATION. Revised in round 1: expected "/tmp/a%20b.xml"; xmlPathToURI returns
     * the path unchanged (its documentation does not promise escaping). */
    CHECK("uri-p8 path to URI", streq_free(xmlPathToURI(BAD_CAST "/tmp/a b.xml"), "/tmp/a b.xml"));

    /* 2. serialization options */
    static const char src[] = "<?xml version='1.0'?><r a='1'><e/><t>x &amp; \xc3\xa9\xe2\x82\xac</t><s>  </s></r>";
    xmlDocPtr d = xmlReadMemory(src, sizeof(src) - 1, "s.xml", NULL, 0);
    save(d, NULL, XML_SAVE_NO_DECL);
    CHECK("save-1 NO_DECL", strncmp(out, "<r", 2) == 0);
    save(d, NULL, XML_SAVE_NO_EMPTY);
    CHECK("save-2 NO_EMPTY writes end tags", strstr(out, "<e></e>") != NULL);
    save(d, NULL, XML_SAVE_FORMAT);
    CHECK("save-3 FORMAT indents", strstr(out, "\n  <e/>\n") != NULL);
    save(d, "ISO-8859-1", 0);
    CHECK("save-4 Latin-1: e-acute as byte, euro as char ref", strstr(out, "x &amp; \xe9&#8364;") != NULL &&
          strstr(out, "encoding=\"ISO-8859-1\"") != NULL);
    save(d, "US-ASCII", 0);
    CHECK("save-5 ASCII: non-ASCII as char refs", strstr(out, "&#233;&#8364;") != NULL);
#ifdef LIBXML_HTML_ENABLED
    save(d, NULL, XML_SAVE_AS_HTML | XML_SAVE_NO_DECL);
    CHECK("save-6 AS_HTML: no self-closing", strstr(out, "<e></e>") != NULL && strstr(out, "<?xml") == NULL);
#else
    GEN_SKIP("save-6", "needs HTML");
#endif
    xmlNodePtr t = xmlFirstElementChild(xmlDocGetRootElement(d))->next;
    xmlBufferPtr nb = xmlBufferCreate();
    CHECK("save-7 node dump", xmlNodeDump(nb, d, t, 0, 0) > 0 &&
          strcmp((char *) xmlBufferContent(nb), "<t>x &amp; \xc3\xa9\xe2\x82\xac</t>") == 0);
    xmlBufferFree(nb);
    xmlChar *mem = NULL; int len = 0;
    xmlDocDumpFormatMemoryEnc(d, &mem, &len, "UTF-16", 0);   /* round 1: was 1, indentation added text */
    CHECK("save-8 UTF-16 dump has BOM", mem && len > 4 && ((mem[0] == 0xFF && mem[1] == 0xFE) || (mem[0] == 0xFE && mem[1] == 0xFF)));
    xmlDocPtr back = mem ? xmlReadMemory((char *) mem, len, "u16.xml", NULL, 0) : NULL;
    CHECK("save-9 UTF-16 output parses back", back && streq_free(xmlNodeGetContent(xmlDocGetRootElement(back)), "x & \xc3\xa9\xe2\x82\xac  "));
    xmlFreeDoc(back); xmlFree(mem);

    /* 3. input encodings */
    static const char latin1[] = "<?xml version='1.0' encoding='ISO-8859-1'?><r>caf\xe9</r>";
    xmlDocPtr l1 = xmlReadMemory(latin1, sizeof(latin1) - 1, "l1.xml", NULL, 0);
    CHECK("enc-1 Latin-1 input converted to UTF-8", l1 && streq_free(xmlNodeGetContent(xmlDocGetRootElement(l1)), "caf\xc3\xa9"));
    xmlFreeDoc(l1);
    static const char u16le[] = "\xff\xfe<\0r\0>\0\xe9\0<\0/\0r\0>\0";
    xmlDocPtr le = xmlReadMemory(u16le, sizeof(u16le) - 1, "le.xml", NULL, 0);
    CHECK("enc-2 UTF-16LE with BOM", le && streq_free(xmlNodeGetContent(xmlDocGetRootElement(le)), "\xc3\xa9"));
    xmlFreeDoc(le);
    /* Revised in round 1: enc-3/enc-4 passed a length of 7 for these 8-byte inputs, so the
     * documents were truncated (LLM error); enc-4 then passed for the wrong reason. */
    static const char e9[] = "<r>\xe9</r>";
    xmlDocPtr ov = xmlReadMemory(e9, sizeof(e9) - 1, "ov.xml", "ISO-8859-15", 0);
    CHECK("enc-3 encoding override", ov && streq_free(xmlNodeGetContent(xmlDocGetRootElement(ov)), "\xc3\xa9"));
    xmlFreeDoc(ov);
    xmlDocPtr badu = xmlReadMemory(e9, sizeof(e9) - 1, "bad.xml", NULL, 0);
    CHECK("enc-4 invalid UTF-8 rejected", badu == NULL);
    xmlFreeDoc(badu);
    CHECK("enc-5 parse encoding names", xmlParseCharEncoding("utf-16le") == XML_CHAR_ENCODING_UTF16LE &&
          xmlParseCharEncoding("latin1") == XML_CHAR_ENCODING_8859_1 && xmlParseCharEncoding("no-such") == XML_CHAR_ENCODING_ERROR);
    xmlCharEncodingHandlerPtr h = xmlFindCharEncodingHandler("ISO-8859-2");
    CHECK("enc-6 ISO-8859-2 handler", h != NULL);
    xmlCharEncCloseFunc(h);
    unsigned char lat[] = {'c', 'a', 'f', 0xe9}; unsigned char utf[16]; int ul = sizeof(utf), ll = 4;
    CHECK("enc-8 isolat1ToUTF8", isolat1ToUTF8(utf, &ul, lat, &ll) >= 0 && ul == 5 && utf[3] == 0xc3 && utf[4] == 0xa9);
    unsigned char back1[16]; int bl = sizeof(back1); ll = ul;
    CHECK("enc-9 UTF8Toisolat1", UTF8Toisolat1(back1, &bl, utf, &ll) >= 0 && bl == 4 && back1[3] == 0xe9);

#ifdef LIBXML_DEBUG_ENABLED
    /* 4. debug dumps (debugXML.h) */
    FILE *f = tmpfile();
    xmlDebugDumpDocument(f, d);
    xmlDebugDumpNode(f, t, 1);
    xmlDebugDumpAttrList(f, xmlDocGetRootElement(d)->properties, 0);
    xmlDebugDumpString(f, BAD_CAST "short");
    long n = ftell(f); rewind(f);
    char dbg[8192] = {0}; fread(dbg, 1, sizeof(dbg) - 1, f); fclose(f);
    CHECK("dbg-1 document dump", n > 0 && strstr(dbg, "DOCUMENT") && strstr(dbg, "ELEMENT r") && strstr(dbg, "ATTRIBUTE a"));
    CHECK("dbg-2 text content shown", strstr(dbg, "TEXT") != NULL);
    f = tmpfile();
    CHECK("dbg-3 consistent document checks clean", xmlDebugCheckDocument(f, d) == 0);
    fclose(f);
    static const char dtdsrc[] = "<!DOCTYPE r [<!ELEMENT r (#PCDATA)><!ATTLIST r x CDATA #IMPLIED><!ENTITY e 'v'>]><r>&e;</r>";
    xmlDocPtr dd = xmlReadMemory(dtdsrc, sizeof(dtdsrc) - 1, "dd.xml", NULL, 0);
    f = tmpfile();
    xmlDebugDumpDTD(f, dd->intSubset);
    xmlDebugDumpEntities(f, dd);
    xmlDebugDumpDocumentHead(f, dd);
    rewind(f); memset(dbg, 0, sizeof(dbg)); fread(dbg, 1, sizeof(dbg) - 1, f); fclose(f);
    CHECK("dbg-4 DTD and entity dump", strstr(dbg, "DTD(r)") && strstr(dbg, "e : INTERNAL GENERAL") && strstr(dbg, "ATTRDECL(x) for r CDATA IMPLIED"));
    xmlFreeDoc(dd);
#else
    GEN_SKIP("dbg-*", "needs DEBUG");
#endif
    xmlFreeDoc(d);
    GEN_DONE("gen_cov_io");
}
