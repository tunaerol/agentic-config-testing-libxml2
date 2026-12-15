/* Round 3, option interaction: ZLIB x output x (XPATH: C14N) x (writer) x reading back.
 *
 * Runs in EVERY configuration. libxml2 has public compression settings
 * (xmlSetDocCompressMode, the 'compression' argument of the output and
 * writer functions) that exist whether or not ZLIB is compiled in.
 * With ZLIB the files must be gzip files that read back to the same
 * document; without ZLIB the setting must be ignored and the file must be
 * plain XML (tree.h: "compression ratio ... ZLIB based").
 * The ZLIB-on paths are code that the default build (ZLIB off) never runs.
 *
 * Oracle: tree.h / xmlsave.h / xmlIO.h / xmlwriter.h / c14n.h doc comments,
 * RFC 1952 (gzip magic 1f 8b), parser.h (XML_PARSE_UNZIP).
 */
#include "gen_common.h"
#include <fcntl.h>
#include <unistd.h>
#include <libxml/xmlIO.h>
#include <libxml/xmlsave.h>
#ifdef LIBXML_WRITER_ENABLED
#include <libxml/xmlwriter.h>
#endif
#ifdef LIBXML_C14N_ENABLED
#include <libxml/c14n.h>
#endif

/* 1 = gzip file, 0 = plain file starting with '<', -1 = missing/other */
static int kind(const char *path) {
    unsigned char b[2] = {0, 0};
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    size_t n = fread(b, 1, 2, f);
    fclose(f);
    if (n == 2 && b[0] == 0x1f && b[1] == 0x8b) return 1;
    if (n >= 1 && b[0] == '<') return 0;
    return -1;
}

#ifdef LIBXML_ZLIB_ENABLED
static const int EXPECT = 1;
#else
static const int EXPECT = 0;
#endif

/* Read a written file back (decompressing if needed) and check the root/child. */
static int reads_back(const char *path, const char *child) {
    xmlDocPtr d = xmlReadFile(path, NULL, XML_PARSE_UNZIP);
    int ok = d && xmlDocGetRootElement(d) && xmlDocGetRootElement(d)->children &&
             xmlStrEqual(xmlDocGetRootElement(d)->children->name, BAD_CAST child);
    xmlFreeDoc(d);
    return ok;
}

int main(void) {
    gen_quiet();
    xmlDocPtr doc = xmlReadMemory("<r><c>text</c></r>", 18, "m.xml", NULL, 0);
    CHECK("zout-0.0 source document parsed", doc != NULL);
    if (!doc) GEN_DONE("gen_int_zlib_output");

    /* 1.x document compression mode + xmlSaveFile */
    xmlSetDocCompressMode(doc, 9);
    CHECK("zout-1.0 xmlGetDocCompressMode returns the value set",
          xmlGetDocCompressMode(doc) == 9);
    CHECK("zout-1.1 xmlSaveFile with compress mode 9 writes", xmlSaveFile("o1.xml", doc) > 0);
    CHECK("zout-1.2 file is gzip with ZLIB, plain XML without", kind("o1.xml") == EXPECT);
    CHECK("zout-1.3 file reads back to the same document", reads_back("o1.xml", "c"));
    CHECK("zout-1.4 xmlSaveFormatFileEnc honours the compress mode too",
          xmlSaveFormatFileEnc("o2.xml", doc, "UTF-8", 1) > 0 && kind("o2.xml") == EXPECT);
    xmlSetDocCompressMode(doc, 0);
    CHECK("zout-1.5 compress mode 0 writes plain XML in every build",
          xmlSaveFile("o3.xml", doc) > 0 && kind("o3.xml") == 0);
    xmlSetDocCompressMode(doc, 42);
    CHECK("zout-1.6 out-of-range compress mode is clamped to 9", xmlGetDocCompressMode(doc) == 9);
    xmlSetDocCompressMode(doc, -3);
    CHECK("zout-1.7 negative compress mode is clamped to 0", xmlGetDocCompressMode(doc) == 0);

    /* 2.x global default compression (deprecated API, still exported) */
    xmlSetDocCompressMode(doc, -1);
    xmlSetCompressMode(5);
    CHECK("zout-2.0 xmlGetCompressMode returns the global value", xmlGetCompressMode() == 5);
    xmlSetCompressMode(0);

    /* 3.x output buffer with explicit compression */
    xmlOutputBufferPtr ob = xmlOutputBufferCreateFilename("o4.xml", NULL, 6);
    CHECK("zout-3.0 xmlOutputBufferCreateFilename(compression 6)", ob != NULL);
    if (ob) {
        xmlNodeDumpOutput(ob, doc, xmlDocGetRootElement(doc), 0, 0, NULL);
        CHECK("zout-3.1 closing the buffer reports bytes written", xmlOutputBufferClose(ob) > 0);
        CHECK("zout-3.2 buffer output is gzip with ZLIB, plain without", kind("o4.xml") == EXPECT);
        CHECK("zout-3.3 buffer output reads back", reads_back("o4.xml", "c"));
    }

    /* 4.x xmlSaveToFilename ignores compression (xmlsave.c: TODO), so plain everywhere */
    xmlSaveCtxtPtr sc = xmlSaveToFilename("o5.xml", "UTF-8", 0);
    CHECK("zout-4.0 xmlSaveToFilename opens", sc != NULL);
    if (sc) {
        xmlSaveDoc(sc, doc);
        xmlSaveClose(sc);
        CHECK("zout-4.1 xmlSaveToFilename writes plain XML", kind("o5.xml") == 0 && reads_back("o5.xml", "c"));
    }

#ifdef LIBXML_WRITER_ENABLED
    /* 5.x writer with compression (xmlwriter.h: "compression: compress the output?") */
    xmlTextWriterPtr w = xmlNewTextWriterFilename("o6.xml", 1);
    CHECK("zout-5.0 xmlNewTextWriterFilename(compression 1)", w != NULL);
    if (w) {
        xmlTextWriterStartDocument(w, NULL, NULL, NULL);
        xmlTextWriterStartElement(w, BAD_CAST "r");
        xmlTextWriterWriteElement(w, BAD_CAST "w", BAD_CAST "x");
        xmlTextWriterEndDocument(w);
        xmlFreeTextWriter(w);
        CHECK("zout-5.1 writer output is gzip with ZLIB, plain without", kind("o6.xml") == EXPECT);
        CHECK("zout-5.2 writer output reads back", reads_back("o6.xml", "w"));
    }
#else
    GEN_SKIP("zout-5.*", "needs WRITER");
#endif

#ifdef LIBXML_C14N_ENABLED
    /* 6.x canonical XML to a file; compression -1 means "use the global default" */
    xmlSetCompressMode(9);
    CHECK("zout-6.0 xmlC14NDocSave(compression -1) succeeds",
          xmlC14NDocSave(doc, NULL, XML_C14N_1_0, NULL, 0, "o7.xml", -1) > 0);
    CHECK("zout-6.1 C14N with global mode 9: gzip with ZLIB, plain without", kind("o7.xml") == EXPECT);
    CHECK("zout-6.2 C14N output reads back", reads_back("o7.xml", "c"));
    xmlSetCompressMode(0);
    CHECK("zout-6.3 xmlC14NDocSave(compression 0) is plain everywhere",
          xmlC14NDocSave(doc, NULL, XML_C14N_1_0, NULL, 0, "o8.xml", 0) > 0 && kind("o8.xml") == 0);
#else
    GEN_SKIP("zout-6.*", "needs C14N (XPATH)");
#endif

    /* 7.x reading from a file descriptor with and without XML_PARSE_UNZIP */
    xmlSetDocCompressMode(doc, 9);
    xmlSaveFile("o9.xml", doc);
    int fd = open("o9.xml", O_RDONLY);
    xmlDocPtr r = fd >= 0 ? xmlReadFd(fd, "o9.xml", NULL, XML_PARSE_UNZIP) : NULL;
    if (fd >= 0) close(fd);
    CHECK("zout-7.0 xmlReadFd + XML_PARSE_UNZIP reads the saved file", r != NULL);
    xmlFreeDoc(r);
    fd = open("o9.xml", O_RDONLY);
    r = fd >= 0 ? xmlReadFd(fd, "o9.xml", NULL, 0) : NULL;
    if (fd >= 0) close(fd);
    /* Without UNZIP a gzip file is not decompressed (parser.h); a plain one parses. */
    CHECK("zout-7.1 xmlReadFd without UNZIP: fails on gzip, works on plain",
          EXPECT ? r == NULL : r != NULL);
    xmlFreeDoc(r);

    xmlFreeDoc(doc);
    const char *files[] = {"o1.xml", "o2.xml", "o3.xml", "o4.xml", "o5.xml", "o6.xml", "o7.xml", "o8.xml", "o9.xml"};
    for (unsigned i = 0; i < sizeof(files) / sizeof(*files); i++) remove(files[i]);
    GEN_DONE("gen_int_zlib_output");
}
