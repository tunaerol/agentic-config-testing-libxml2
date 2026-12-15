/* Round 3, 3-way interaction: XINCLUDE x XPATH (XPointer) x ZLIB.
 *
 * Runs in every build that has XInclude (all 19 here). XInclude can select
 * part of the included document with an XPointer (needs XPATH, because
 * configure turns XPointer off with XPATH) and can include gzip files when
 * decompression is enabled (needs ZLIB, and XML_PARSE_UNZIP since 2.14).
 *
 * Oracle: XInclude 1.0 (3.2: a resource error / unsupported fragment is a
 * fatal error unless a fallback is given), xinclude.h (xmlXIncludeProcessFlags
 * returns the number of substitutions, or -1 on error), parser.h.
 */
#include "gen_common.h"
#ifdef LIBXML_XINCLUDE_ENABLED
#include <libxml/xinclude.h>
#endif

#define XI "xmlns:xi='http://www.w3.org/2001/XInclude'"

#ifdef LIBXML_XINCLUDE_ENABLED
/* Process a document text in the current directory; returns the result code and
 * the number of <item> elements in the result. */
static int run(const char *text, int flags, int *items) {
    xmlDocPtr d = xmlReadMemory(text, (int) strlen(text), "main.xml", NULL, flags);
    *items = -1;
    if (!d) return -2;
    int r = xmlXIncludeProcessFlags(d, flags);
    int n = 0;
    for (xmlNodePtr c = xmlDocGetRootElement(d)->children; c; c = c->next)
        if (c->type == XML_ELEMENT_NODE && xmlStrEqual(c->name, BAD_CAST "item")) n++;
    *items = n;
    xmlFreeDoc(d);
    return r;
}
#endif

int main(void) {
    gen_quiet();
#ifdef LIBXML_XINCLUDE_ENABLED
    int n, r;
    gen_write("part.xml", "<list><item id='i1'/><item id='i2'/><other/></list>");
    gen_write("note.txt", "plain text");

    r = run("<doc " XI "><xi:include href='part.xml'/></doc>", 0, &n);
    CHECK("xxz-1.0 whole-document include works", r == 1);
    r = run("<doc " XI "><xi:include href='note.txt' parse='text'/></doc>", 0, &n);
    CHECK("xxz-1.1 parse='text' include works", r == 1);
    r = run("<doc " XI "><xi:include href='missing.xml'><xi:fallback><item/></xi:fallback></xi:include></doc>", 0, &n);
    CHECK("xxz-1.2 fallback used for a missing resource", r >= 0 && n == 1);
    r = run("<doc " XI "><xi:include href='missing.xml'/></doc>", 0, &n);
    CHECK("xxz-1.3 missing resource without fallback is an error", r == -1);

    /* 2.x XPointer: with XPATH the items are selected; without it, the spec
     * requires an error (or the fallback), not a silent empty result. */
    r = run("<doc " XI "><xi:include href='part.xml' xpointer='xpointer(/list/item)'/></doc>", 0, &n);
#ifdef LIBXML_XPTR_ENABLED
    CHECK("xxz-2.0 xpointer(/list/item) includes the two items", r == 1 && n == 2);
#else
    CHECK("xxz-2.0 xpointer() without XPointer support is reported as an error (finding 2)", r == -1);
#endif
    r = run("<doc " XI "><xi:include href='part.xml' xpointer='element(/1/2)'/></doc>", 0, &n);
#ifdef LIBXML_XPTR_ENABLED
    CHECK("xxz-2.1 element(/1/2) includes the second item", r == 1 && n == 1);
#else
    CHECK("xxz-2.1 element() without XPointer support is reported as an error", r == -1);
#endif
    r = run("<doc " XI "><xi:include href='part.xml' xpointer='xpointer(/list/item)'>"
            "<xi:fallback><item/><item/><item/></xi:fallback></xi:include></doc>", 0, &n);
#ifdef LIBXML_XPTR_ENABLED
    CHECK("xxz-2.2 fallback ignored when the xpointer succeeds", r >= 0 && n == 2);
#else
    CHECK("xxz-2.2 without XPointer the fallback is used", r >= 0 && n == 3);
#endif

    /* 3.x gzip-compressed included resource */
#ifdef LIBXML_ZLIB_ENABLED
    gen_write_gz("part.xml.gz", "<list><item/><item/><item/></list>");
    r = run("<doc " XI "><xi:include href='part.xml.gz'/></doc>", XML_PARSE_UNZIP, &n);
    CHECK("xxz-3.0 gzip resource included with XML_PARSE_UNZIP", r == 1);
    r = run("<doc " XI "><xi:include href='part.xml.gz'/></doc>", 0, &n);
    CHECK("xxz-3.1 gzip resource without XML_PARSE_UNZIP is an error", r == -1);
#ifdef LIBXML_XPTR_ENABLED
    r = run("<doc " XI "><xi:include href='part.xml.gz' xpointer='xpointer(count(/list/item))'/></doc>",
            XML_PARSE_UNZIP, &n);
    /* CHARACTERIZATION: the XPointer Framework calls a pointer that identifies no
     * subresource an error; libxml2 treats a non-node result as "no subresource"
     * (xpointer.c xmlXPtrEvalFullXPtr) and the include then adds nothing, no error. */
    CHECK("xxz-3.2 xpointer() returning a number: nothing included, no error (characterization)",
          r >= 0 && n == 0);
    r = run("<doc " XI "><xi:include href='part.xml.gz' xpointer='xpointer(/list/item[position()>1])'/></doc>",
            XML_PARSE_UNZIP, &n);
    CHECK("xxz-3.3 XPointer over a decompressed resource (3 options together)", r == 1 && n == 2);
#else
    GEN_SKIP("xxz-3.2/3.3", "needs XPATH");
#endif
    remove("part.xml.gz");
#else
    GEN_SKIP("xxz-3.*", "needs ZLIB");
#endif
    remove("part.xml");
    remove("note.txt");
#else
    GEN_SKIP("xxz-*", "needs XINCLUDE");
#endif
    GEN_DONE("gen_int_xinclude_xpath_zlib");
}
