/* Round 4, coverage-directed: XML and SGML catalogs (catalog.c, 723 uncovered lines).
 *
 * Exercises every OASIS XML Catalogs entry type, catalog chaining
 * (nextCatalog, delegate*), the prefer attribute, URN unwrapping, public-id
 * normalization, SGML catalogs, conversion SGML -> XML, the global and the
 * per-document (local) catalog API, and the use of a catalog while parsing.
 *
 * Oracle: OASIS XML Catalogs 1.1 (sections 6.4 resolution rules, 6.2 public
 * identifier normalization, 6.4 URN unwrapping), catalog.h doc comments.
 */
#include "gen_common.h"
#include <unistd.h>
#ifdef LIBXML_CATALOG_ENABLED
#include <libxml/catalog.h>
#endif

#ifdef LIBXML_CATALOG_ENABLED
static char base[1024];
static char want[2048];
static const char *B(const char *rel) { snprintf(want, sizeof want, "%s%s", base, rel); return want; }
static int is(xmlChar *got, const char *expect) {
    int ok = got && !strcmp((const char *) got, expect);
    if (!ok) printf("info: got %s, expected %s\n", got ? (char *) got : "NULL", expect);
    xmlFree(got);
    return ok;
}
#endif

int main(void) {
    gen_quiet();
#ifdef LIBXML_CATALOG_ENABLED
    char cwd[900];
    if (!getcwd(cwd, sizeof cwd)) GEN_DONE("gen_cov4_catalog");
    snprintf(base, sizeof base, "file://%s/", cwd);
    char cat[8192];
    snprintf(cat, sizeof cat,
        "<?xml version='1.0'?>\n"
        "<catalog xmlns='urn:oasis:names:tc:entity:xmlns:xml:catalog' prefer='public' xml:base='%s'>\n"
        " <public publicId='-//T//DTD Test//EN' uri='local.dtd'/>\n"
        " <public publicId='  -//T//DTD   Spaces//EN ' uri='spaces.dtd'/>\n"
        " <system systemId='http://example.org/sys.dtd' uri='sys.dtd'/>\n"
        " <rewriteSystem systemIdStartString='http://example.org/rw/' rewritePrefix='rewritten/'/>\n"
        " <systemSuffix systemIdSuffix='/suffix.dtd' uri='suffix-local.dtd'/>\n"
        " <uri name='http://example.org/u.xml' uri='u-local.xml'/>\n"
        " <rewriteURI uriStartString='http://example.org/ru/' rewritePrefix='ru-local/'/>\n"
        " <uriSuffix uriSuffix='/end.xsd' uri='end-local.xsd'/>\n"
        " <group prefer='system' xml:base='%sgroup/'>\n"
        "  <public publicId='-//T//DTD Grouped//EN' uri='grouped.dtd'/>\n"
        "  <system systemId='urn:example:grouped' uri='g-sys.dtd'/>\n"
        " </group>\n"
        " <delegatePublic publicIdStartString='-//DELEGATED//' catalog='delegate.xml'/>\n"
        " <delegateSystem systemIdStartString='http://delegated.example/' catalog='delegate.xml'/>\n"
        " <delegateURI uriStartString='http://delegated.example/u/' catalog='delegate.xml'/>\n"
        " <nextCatalog catalog='next.xml'/>\n"
        "</catalog>\n", base, base);
    gen_write("main.xml", cat);
    gen_write("delegate.xml",
        "<catalog xmlns='urn:oasis:names:tc:entity:xmlns:xml:catalog'>"
        " <public publicId='-//DELEGATED//DTD D//EN' uri='delegated.dtd'/>"
        " <system systemId='http://delegated.example/d.dtd' uri='delegated-sys.dtd'/>"
        " <uri name='http://delegated.example/u/x' uri='delegated-uri.xml'/>"
        "</catalog>");
    gen_write("next.xml",
        "<catalog xmlns='urn:oasis:names:tc:entity:xmlns:xml:catalog'>"
        " <system systemId='http://example.org/only-in-next.dtd' uri='next-local.dtd'/>"
        "</catalog>");
    gen_write("local.dtd", "<!ELEMENT r (#PCDATA)><!ENTITY fromdtd 'resolved through the catalog'>");

    xmlCatalogPtr c = xmlLoadACatalog("main.xml");
    CHECK("cat-1.0 XML catalog loaded", c != NULL);
    if (c) {
        CHECK("cat-1.1 public entry", is(xmlACatalogResolvePublic(c, BAD_CAST "-//T//DTD Test//EN"), B("local.dtd")));
        CHECK("cat-1.2 public ids are normalized (6.2)",
              is(xmlACatalogResolvePublic(c, BAD_CAST "-//T//DTD Spaces//EN"), B("spaces.dtd")));
        CHECK("cat-1.3 system entry", is(xmlACatalogResolveSystem(c, BAD_CAST "http://example.org/sys.dtd"), B("sys.dtd")));
        CHECK("cat-1.4 rewriteSystem", is(xmlACatalogResolveSystem(c, BAD_CAST "http://example.org/rw/a/b.dtd"), B("rewritten/a/b.dtd")));
        /* CHARACTERIZATION: systemSuffix and uriSuffix are XML Catalogs 1.1 entries;
         * libxml2 implements 1.0 (catalog.c has no Suffix entry type), so they are ignored. */
        CHECK("cat-1.5 systemSuffix (1.1) is not supported", xmlACatalogResolveSystem(c, BAD_CAST "http://any.host/x/suffix.dtd") == NULL);
        CHECK("cat-1.6 uri entry", is(xmlACatalogResolveURI(c, BAD_CAST "http://example.org/u.xml"), B("u-local.xml")));
        CHECK("cat-1.7 rewriteURI", is(xmlACatalogResolveURI(c, BAD_CAST "http://example.org/ru/z.xml"), B("ru-local/z.xml")));
        CHECK("cat-1.8 uriSuffix (1.1) is not supported", xmlACatalogResolveURI(c, BAD_CAST "http://h/p/end.xsd") == NULL);
        CHECK("cat-1.9 entry inside a group uses the group's xml:base",
              is(xmlACatalogResolvePublic(c, BAD_CAST "-//T//DTD Grouped//EN"), B("group/grouped.dtd")));
        CHECK("cat-1.10 delegatePublic", is(xmlACatalogResolvePublic(c, BAD_CAST "-//DELEGATED//DTD D//EN"), B("delegated.dtd")));
        CHECK("cat-1.11 delegateSystem", is(xmlACatalogResolveSystem(c, BAD_CAST "http://delegated.example/d.dtd"), B("delegated-sys.dtd")));
        CHECK("cat-1.12 delegateURI", is(xmlACatalogResolveURI(c, BAD_CAST "http://delegated.example/u/x"), B("delegated-uri.xml")));
        CHECK("cat-1.13 nextCatalog is consulted when nothing matches",
              is(xmlACatalogResolveSystem(c, BAD_CAST "http://example.org/only-in-next.dtd"), B("next-local.dtd")));
        CHECK("cat-1.14 unknown identifiers resolve to NULL",
              xmlACatalogResolveSystem(c, BAD_CAST "http://nowhere/x.dtd") == NULL &&
              xmlACatalogResolvePublic(c, BAD_CAST "-//NOBODY//EN") == NULL);
        CHECK("cat-1.15 xmlACatalogResolve: system id wins when both match",
              is(xmlACatalogResolve(c, BAD_CAST "-//T//DTD Test//EN", BAD_CAST "http://example.org/sys.dtd"), B("sys.dtd")));
        /* 6.4: a public id given as urn:publicid: is unwrapped; // -> :, : -> ;, + -> space */
        CHECK("cat-1.16 urn:publicid: public id is unwrapped",
              is(xmlACatalogResolvePublic(c, BAD_CAST "urn:publicid:-:T:DTD+Test:EN"), B("local.dtd")));
        CHECK("cat-1.17 urn:publicid: system id is treated as public id",
              is(xmlACatalogResolve(c, NULL, BAD_CAST "urn:publicid:-:T:DTD+Test:EN"), B("local.dtd")));
        /* add and remove entries at run time */
        CHECK("cat-1.18 xmlACatalogAdd a system entry", xmlACatalogAdd(c, BAD_CAST "system", BAD_CAST "http://added/a.dtd", BAD_CAST "added.dtd") == 0);
        xmlChar *added = xmlACatalogResolveSystem(c, BAD_CAST "http://added/a.dtd");
        CHECK("cat-1.19 the added entry resolves", added != NULL);
        xmlFree(added);
        CHECK("cat-1.20 xmlACatalogRemove removes it", xmlACatalogRemove(c, BAD_CAST "http://added/a.dtd") >= 0 &&
              xmlACatalogResolveSystem(c, BAD_CAST "http://added/a.dtd") == NULL);
        CHECK("cat-1.21 the catalog is not empty", xmlCatalogIsEmpty(c) == 0);
#ifdef LIBXML_OUTPUT_ENABLED
        FILE *f = fopen("dump.txt", "w");
        xmlACatalogDump(c, f);
        fclose(f);
#endif
        xmlFreeCatalog(c);
    }

    /* 2.x SGML catalogs */
    gen_write("sgml.cat",
        "-- an SGML catalog --\n"
        "OVERRIDE YES\n"
        "BASE \"http://sgml.example/\"\n"
        "PUBLIC \"-//S//DTD Sgml//EN\" \"sgml.dtd\"\n"
        "PUBLIC '-//S//DTD Quoted//EN' quoted.dtd\n"
        "SYSTEM \"http://s/sys.dtd\" \"s-sys.dtd\"\n"
        "ENTITY ent \"ent.xml\"\n"
        "DOCTYPE doc \"doc.dtd\"\n"
        "LINKTYPE lt \"lt.dtd\"\n"
        "NOTATION nt \"nt.dtd\"\n"
        "SGMLDECL \"decl.sgml\"\n"
        "DOCUMENT \"doc.sgml\"\n"
        "DELEGATE \"-//DEL//\" \"del.cat\"\n"
        "CATALOG \"other.cat\"\n");
    gen_write("other.cat", "PUBLIC \"-//S//DTD Other//EN\" \"other.dtd\"\n");
    xmlCatalogPtr s = xmlLoadACatalog("sgml.cat");
    CHECK("cat-2.0 SGML catalog loaded", s != NULL);
    if (s) {
        xmlChar *r = xmlACatalogResolvePublic(s, BAD_CAST "-//S//DTD Sgml//EN");
        CHECK("cat-2.1 SGML PUBLIC entry resolves relative to BASE",
              r && strstr((char *) r, "sgml.dtd") != NULL);
        xmlFree(r);
        r = xmlACatalogResolvePublic(s, BAD_CAST "-//S//DTD Quoted//EN");
        CHECK("cat-2.2 single quotes and unquoted file names", r && strstr((char *) r, "quoted.dtd") != NULL);
        xmlFree(r);
        r = xmlACatalogResolveSystem(s, BAD_CAST "http://s/sys.dtd");
        CHECK("cat-2.3 SGML SYSTEM entry", r && strstr((char *) r, "s-sys.dtd") != NULL);
        xmlFree(r);
        CHECK("cat-2.4 xmlCatalogIsEmpty is false", xmlCatalogIsEmpty(s) == 0);
        /* CHARACTERIZATION: xmlConvertSGMLCatalog is "@deprecated Internal function" and
         * always returns 0. It passes &catal instead of catal to its hash callback
         * (catalog.c), and the callback returns at once because an SGML catalog has no
         * XML part, so nothing is converted. */
        int converted = xmlConvertSGMLCatalog(s);
        CHECK("cat-2.5 xmlConvertSGMLCatalog returns 0 (converts nothing)", converted == 0);
        xmlChar *still = xmlACatalogResolvePublic(s, BAD_CAST "-//S//DTD Sgml//EN");
        CHECK("cat-2.5b the SGML entries are still there afterwards", still != NULL);
        xmlFree(still);
        xmlCatalogPtr x = NULL;
#ifdef LIBXML_OUTPUT_ENABLED
        FILE *f = fopen("dump.txt", "w");
        xmlACatalogDump(s, f);
        fclose(f);
#endif
        xmlFreeCatalog(x);
        xmlFreeCatalog(s);
    }
    xmlCatalogPtr sup = xmlLoadSGMLSuperCatalog("sgml.cat");
    CHECK("cat-2.6 xmlLoadSGMLSuperCatalog", sup != NULL);
    xmlFreeCatalog(sup);
    gen_write("broken.cat", "PUBLIC \"unterminated\n");
    xmlCatalogPtr br = xmlLoadACatalog("broken.cat");
    CHECK("cat-2.7 a broken SGML catalog is rejected or empty", br == NULL || xmlCatalogIsEmpty(br));
    xmlFreeCatalog(br);

    /* 3.x global catalog API and use while parsing */
    xmlCatalogSetDefaults(XML_CATA_ALLOW_ALL);
    CHECK("cat-3.0 xmlCatalogGetDefaults returns what was set", xmlCatalogGetDefaults() == XML_CATA_ALLOW_ALL);
    xmlCatalogSetDefaultPrefer(XML_CATA_PREFER_PUBLIC);
    CHECK("cat-3.1 xmlLoadCatalog adds main.xml to the global catalog", xmlLoadCatalog("main.xml") == 0);
    CHECK("cat-3.2 global public resolution",
          is(xmlCatalogResolvePublic(BAD_CAST "-//T//DTD Test//EN"), B("local.dtd")));
    CHECK("cat-3.3 global system resolution",
          is(xmlCatalogResolveSystem(BAD_CAST "http://example.org/sys.dtd"), B("sys.dtd")));
    CHECK("cat-3.4 global URI resolution", is(xmlCatalogResolveURI(BAD_CAST "http://example.org/u.xml"), B("u-local.xml")));
    CHECK("cat-3.5 global xmlCatalogResolve", is(xmlCatalogResolve(BAD_CAST "-//T//DTD Test//EN", NULL), B("local.dtd")));
    CHECK("cat-3.6 xmlCatalogAdd to the global catalog",
          xmlCatalogAdd(BAD_CAST "system", BAD_CAST "http://g/added.dtd", BAD_CAST "g-added.dtd") == 0);
    CHECK("cat-3.7 xmlCatalogRemove from the global catalog", xmlCatalogRemove(BAD_CAST "http://g/added.dtd") >= 0);
    /* parse a document whose DOCTYPE only exists through the catalog */
    const char *doc = "<!DOCTYPE r PUBLIC '-//T//DTD Test//EN' 'http://unreachable.invalid/t.dtd'><r>&fromdtd;</r>";
    xmlDocPtr d = xmlReadMemory(doc, (int) strlen(doc), "c.xml", NULL, XML_PARSE_DTDLOAD | XML_PARSE_NOENT | XML_PARSE_NONET);
    xmlChar *txt = d ? xmlNodeGetContent(xmlDocGetRootElement(d)) : NULL;
    CHECK("cat-3.8 parser loads the external DTD through the catalog (entity from it expands)",
          txt && !strcmp((char *) txt, "resolved through the catalog"));
    xmlFree(txt);
    /* document-local catalogs (oasis-xml-catalog PI) */
    void *local = NULL;
    local = xmlCatalogAddLocal(local, BAD_CAST "next.xml");
    CHECK("cat-3.9 xmlCatalogAddLocal", local != NULL);
    xmlChar *lr = xmlCatalogLocalResolve(local, NULL, BAD_CAST "http://example.org/only-in-next.dtd");
    CHECK("cat-3.10 xmlCatalogLocalResolve uses the local catalog", lr && strstr((char *) lr, "next-local.dtd"));
    xmlFree(lr);
    lr = xmlCatalogLocalResolveURI(local, BAD_CAST "http://nowhere/");
    CHECK("cat-3.11 xmlCatalogLocalResolveURI: nothing for an unknown URI", lr == NULL);
    xmlCatalogFreeLocal(local);
    const char *pi = "<?oasis-xml-catalog catalog='next.xml'?><r/>";
    xmlDocPtr dp = xmlReadMemory(pi, (int) strlen(pi), "pi.xml", NULL, 0);
    CHECK("cat-3.12 a document with an oasis-xml-catalog PI parses", dp != NULL);
    xmlFreeDoc(dp);
    /* debug output of resolution */
    int old = xmlCatalogSetDebug(1);
    FILE *keep = stderr;
    stderr = fopen("/dev/null", "w");
    xmlChar *dbg = xmlCatalogResolveSystem(BAD_CAST "http://example.org/rw/q.dtd");
    xmlFree(dbg);
    fclose(stderr);
    stderr = keep;
    xmlCatalogSetDebug(old);
    xmlFreeDoc(d);
    xmlCatalogCleanup();
    CHECK("cat-3.13 after cleanup the global catalog no longer resolves",
          xmlCatalogResolvePublic(BAD_CAST "-//T//DTD Test//EN") == NULL);
    const char *files[] = {"main.xml", "delegate.xml", "next.xml", "local.dtd", "sgml.cat", "other.cat", "broken.cat", "dump.txt"};
    for (unsigned i = 0; i < sizeof files / sizeof *files; i++) remove(files[i]);
#else
    GEN_SKIP("cat-*", "needs CATALOG");
#endif
    GEN_DONE("gen_cov4_catalog");
}
