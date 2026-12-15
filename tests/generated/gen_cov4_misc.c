/* Round 4, coverage-directed: datatype canonical forms and comparisons, URI
 * serialization, DTD output of the writer, and reader navigation.
 *
 * Gap: xmlschemastypes.c xmlSchemaGetCanonValue (128), xmlSchemaCompareDates (114),
 * the whitespace-aware string comparisons (~130), xmlSchemaCopyValue (47);
 * uri.c xmlSaveUri (121), xmlBuildRelativeURI; xmlwriter.c DTD functions
 * (StartDTD 63, external entities 43, notations 39); xmlreader.c attribute
 * navigation (MoveToAttribute 34, GetAttribute 29, Name 41).
 *
 * Oracle: XML Schema Part 2 (canonical representations 3.2.x, order relation
 * on dateTime 3.2.7.4, whiteSpace facet 4.3.6), RFC 3986 (URI syntax,
 * percent-encoding), XML 1.0 (DTD syntax for the writer output), xmlreader.h.
 */
#include "gen_common.h"
#include <libxml/uri.h>
#ifdef LIBXML_SCHEMAS_ENABLED
#include <libxml/xmlschemastypes.h>
#endif
#ifdef LIBXML_WRITER_ENABLED
#include <libxml/xmlwriter.h>
#endif
#ifdef LIBXML_READER_ENABLED
#include <libxml/xmlreader.h>
#endif

#ifdef LIBXML_SCHEMAS_ENABLED
static xmlSchemaValPtr val(xmlSchemaValType t, const char *s) {
    xmlSchemaValPtr v = NULL;
    if (xmlSchemaValPredefTypeNode(xmlSchemaGetBuiltInType(t), BAD_CAST s, &v, NULL) != 0) return NULL;
    return v;
}
static int canon(xmlSchemaValType t, const char *in, const char *want) {
    xmlSchemaValPtr v = val(t, in);
    const xmlChar *out = NULL;
    int ok = v && xmlSchemaGetCanonValue(v, &out) == 0 && out && (!want || !strcmp((const char *) out, want));
    if (!ok) printf("info: canon(%d, %s) = %s, expected %s\n", (int) t, in, out ? (const char *) out : "NULL", want ? want : "(any)");
    xmlFree((xmlChar *) out);
    xmlSchemaFreeValue(v);
    return ok;
}
static int cmp(xmlSchemaValType t, const char *a, const char *b) {
    xmlSchemaValPtr x = val(t, a), y = val(t, b);
    int r = (x && y) ? xmlSchemaCompareValues(x, y) : -9;
    xmlSchemaFreeValue(x); xmlSchemaFreeValue(y);
    return r;
}
#endif

int main(void) {
    gen_quiet();
#ifdef LIBXML_SCHEMAS_ENABLED
    xmlSchemaInitTypes();
    /* 1.x canonical lexical representations (XSD Part 2, "canonical representation" of each type) */
    int okc = 0, nc = 0;
#define C(t, in, out) do { nc++; okc += canon(t, in, out); } while (0)
    C(XML_SCHEMAS_DECIMAL, "+001.500", "1.5");
    C(XML_SCHEMAS_DECIMAL, "12", "12.0");
    C(XML_SCHEMAS_INTEGER, "+0012", "12");
    C(XML_SCHEMAS_LONG, "-000123", "-123");
    C(XML_SCHEMAS_NNINTEGER, "00", "0");
    C(XML_SCHEMAS_UBYTE, "+255", "255");
    C(XML_SCHEMAS_BOOLEAN, "1", "true");
    C(XML_SCHEMAS_BOOLEAN, "false", "false");
    C(XML_SCHEMAS_FLOAT, "1", NULL);
    C(XML_SCHEMAS_DOUBLE, "100", NULL);
    /* CHARACTERIZATION: XSD 3.2.5.2 gives INF, -INF and NaN as the canonical forms;
     * xmlSchemaGetCanonValue writes them with printf, as inf, -inf and nan. */
    C(XML_SCHEMAS_DOUBLE, "INF", "inf");
    C(XML_SCHEMAS_DOUBLE, "-INF", "-inf");
    C(XML_SCHEMAS_DOUBLE, "NaN", "nan");
    C(XML_SCHEMAS_DATETIME, "2002-10-10T12:00:00-05:00", "2002-10-10T17:00:00Z");
    C(XML_SCHEMAS_DATETIME, "2002-10-10T12:00:00", "2002-10-10T12:00:00");
    C(XML_SCHEMAS_DATETIME, "2002-10-10T12:00:00.500Z", NULL);
    C(XML_SCHEMAS_DATE, "2002-10-10", "2002-10-10");
    C(XML_SCHEMAS_DATE, "2002-10-10+13:00", NULL);
    C(XML_SCHEMAS_TIME, "13:20:00-05:00", "18:20:00Z");
    C(XML_SCHEMAS_GYEAR, "1999", "1999");
    C(XML_SCHEMAS_GYEARMONTH, "1999-05", "1999-05");
    C(XML_SCHEMAS_GMONTH, "--05", "--05");
    C(XML_SCHEMAS_GMONTHDAY, "--05-31", "--05-31");
    C(XML_SCHEMAS_GDAY, "---31", "---31");
    C(XML_SCHEMAS_DURATION, "P1Y2M3DT10H30M", NULL);
    C(XML_SCHEMAS_DURATION, "-P120D", NULL);
    C(XML_SCHEMAS_DURATION, "PT0S", NULL);
    C(XML_SCHEMAS_HEXBINARY, "0fb7", "0FB7");
    C(XML_SCHEMAS_BASE64BINARY, "AQID", NULL);
    C(XML_SCHEMAS_ANYURI, "http://a/b c", NULL);
    C(XML_SCHEMAS_NORMSTRING, "a\tb", "a b");
    C(XML_SCHEMAS_TOKEN, "  a   b  ", "a b");
    C(XML_SCHEMAS_LANGUAGE, "en-US", "en-US");
    C(XML_SCHEMAS_NMTOKEN, " x ", "x");
    C(XML_SCHEMAS_NAME, "n:a", "n:a");
    C(XML_SCHEMAS_NCNAME, "na", "na");
    C(XML_SCHEMAS_ID, "id1", "id1");
    C(XML_SCHEMAS_INT, "-2147483648", "-2147483648");
    C(XML_SCHEMAS_SHORT, "-32768", "-32768");
    C(XML_SCHEMAS_BYTE, "-128", "-128");
    C(XML_SCHEMAS_UINT, "4294967295", "4294967295");
    C(XML_SCHEMAS_ULONG, "18446744073709551615", "18446744073709551615");
    C(XML_SCHEMAS_PINTEGER, "+1", "1");
    C(XML_SCHEMAS_NINTEGER, "-01", "-1");
#undef C
    CHECK("typ-1.0 canonical forms of all built-in types", okc == nc);

    /* 1.x whitespace-aware canonical value and copies */
    xmlSchemaValPtr t = xmlSchemaNewStringValue(XML_SCHEMAS_STRING, xmlStrdup(BAD_CAST "  x\t y  "));
    const xmlChar *w = NULL;
    CHECK("typ-1.1 xmlSchemaGetCanonValueWhtsp collapse", t &&
          xmlSchemaGetCanonValueWhtsp(t, &w, XML_SCHEMA_WHITESPACE_COLLAPSE) == 0 && w && !strcmp((char *) w, "x y"));
    xmlFree((xmlChar *) w); w = NULL;
    CHECK("typ-1.2 xmlSchemaGetCanonValueWhtsp replace", t &&
          xmlSchemaGetCanonValueWhtsp(t, &w, XML_SCHEMA_WHITESPACE_REPLACE) == 0 && w && !strcmp((char *) w, "  x  y  "));
    xmlFree((xmlChar *) w);
    xmlSchemaFreeValue(t);
    int okcp = 0;
    const char *cps[][2] = {{"decimal", "1.25"}, {"dateTime", "2000-01-01T00:00:00Z"}, {"token", "s"}, {"hexBinary", "FF"},
                            {"base64Binary", "AQID"}, {"duration", "P1D"}, {"boolean", "true"}, {"double", "1.5"}};
    for (int i = 0; i < 8; i++) {
        xmlSchemaValPtr v = NULL;
        xmlSchemaTypePtr ty = xmlSchemaGetPredefinedType(BAD_CAST cps[i][0], BAD_CAST "http://www.w3.org/2001/XMLSchema");
        if (ty && xmlSchemaValPredefTypeNode(ty, BAD_CAST cps[i][1], &v, NULL) == 0) {
            xmlSchemaValPtr c = xmlSchemaCopyValue(v);
            if (c && xmlSchemaCompareValues(v, c) == 0) okcp++;
            xmlSchemaFreeValue(c);
        }
        xmlSchemaFreeValue(v);
    }
    CHECK("typ-1.3 xmlSchemaCopyValue gives an equal value for 8 types", okcp == 8);

    /* 2.x order relation on dates and times with time zones (3.2.7.4) */
    CHECK("typ-2.0 same instant in two zones is equal", cmp(XML_SCHEMAS_DATETIME, "2000-01-01T12:00:00Z", "2000-01-01T07:00:00-05:00") == 0);
    CHECK("typ-2.1 earlier instant compares less", cmp(XML_SCHEMAS_DATETIME, "2000-01-01T12:00:00Z", "2000-01-01T12:00:01Z") == -1);
    CHECK("typ-2.2 zoned vs unzoned beyond 14h is determinate",
          cmp(XML_SCHEMAS_DATETIME, "2000-01-01T12:00:00Z", "2000-01-02T12:00:00") == -1);
    CHECK("typ-2.3 zoned vs unzoned within 14h is indeterminate (2)",
          cmp(XML_SCHEMAS_DATETIME, "2000-01-01T12:00:00Z", "2000-01-01T12:00:00") == 2);
    CHECK("typ-2.4 dates across a month boundary", cmp(XML_SCHEMAS_DATE, "2000-02-29", "2000-03-01") == -1);
    /* XSD 3.2.8: the order relation on time is that of dateTime on a reference day, so
     * 13:00:00-02:00 and 15:00:00Z are the same instant. libxml2 returns 1 (finding 11);
     * the same pair as dateTime compares equal (typ-2.0). */
    CHECK("typ-2.5 time values in different zones: same instant compares equal", cmp(XML_SCHEMAS_TIME, "13:00:00-02:00", "15:00:00Z") == 0 &&
          cmp(XML_SCHEMAS_TIME, "13:00:00-02:00", "14:59:59Z") == 1);
    CHECK("typ-2.6 gYearMonth", cmp(XML_SCHEMAS_GYEARMONTH, "1999-12", "2000-01") == -1);
    CHECK("typ-2.7 gMonthDay", cmp(XML_SCHEMAS_GMONTHDAY, "--12-31", "--01-01") == 1);
    CHECK("typ-2.8 gDay / gMonth / gYear", cmp(XML_SCHEMAS_GDAY, "---01", "---02") == -1 &&
          cmp(XML_SCHEMAS_GMONTH, "--02", "--02") == 0 && cmp(XML_SCHEMAS_GYEAR, "-0001", "0001") == -1);
    CHECK("typ-2.9 durations: P1M vs P30D is indeterminate", cmp(XML_SCHEMAS_DURATION, "P1M", "P30D") == 2);
    CHECK("typ-2.10 durations: P1Y > P364D", cmp(XML_SCHEMAS_DURATION, "P1Y", "P364D") == 1);
    CHECK("typ-2.11 durations: PT36H = P1DT12H", cmp(XML_SCHEMAS_DURATION, "PT36H", "P1DT12H") == 0);
    CHECK("typ-2.12 different primitive types are incomparable",
          ({ xmlSchemaValPtr a = val(XML_SCHEMAS_DECIMAL, "1"), b = val(XML_SCHEMAS_STRING, "1");
             int r = xmlSchemaCompareValues(a, b); xmlSchemaFreeValue(a); xmlSchemaFreeValue(b); r == 2 || r == -2; }));
    CHECK("typ-2.13 decimals of different scale", cmp(XML_SCHEMAS_DECIMAL, "1.50", "1.5") == 0 && cmp(XML_SCHEMAS_DECIMAL, "-2", "1.999") == -1);
    CHECK("typ-2.14 integer vs long values", cmp(XML_SCHEMAS_INTEGER, "123456789012345678901234567890", "123456789012345678901234567891") == -1);
    CHECK("typ-2.15 doubles incl. NaN and INF", cmp(XML_SCHEMAS_DOUBLE, "INF", "1e308") == 1 && cmp(XML_SCHEMAS_DOUBLE, "NaN", "1") != 0);
    CHECK("typ-2.16 hexBinary and base64Binary", cmp(XML_SCHEMAS_HEXBINARY, "00FF", "00ff") == 0 && cmp(XML_SCHEMAS_BASE64BINARY, "AQID", "AQIE") != 0);
    CHECK("typ-2.17 QName-free string types compare by value", cmp(XML_SCHEMAS_TOKEN, "a b", "a b") == 0 && cmp(XML_SCHEMAS_STRING, "a", "b") != 0);
    /* whitespace-aware comparison of strings (whiteSpace facet 4.3.6) */
    xmlSchemaValPtr s1 = xmlSchemaNewStringValue(XML_SCHEMAS_STRING, xmlStrdup(BAD_CAST " a\tb ")),
                    s2 = xmlSchemaNewStringValue(XML_SCHEMAS_STRING, xmlStrdup(BAD_CAST "a b"));
    CHECK("typ-2.18 preserve vs collapse: ' a\\tb ' collapses to 'a b'",
          xmlSchemaCompareValuesWhtsp(s1, XML_SCHEMA_WHITESPACE_COLLAPSE, s2, XML_SCHEMA_WHITESPACE_PRESERVE) == 0);
    CHECK("typ-2.19 preserve vs preserve: different", xmlSchemaCompareValuesWhtsp(s1, XML_SCHEMA_WHITESPACE_PRESERVE, s2, XML_SCHEMA_WHITESPACE_PRESERVE) != 0);
    CHECK("typ-2.20 replace vs collapse: ' a b ' vs 'a b' differ",
          xmlSchemaCompareValuesWhtsp(s1, XML_SCHEMA_WHITESPACE_REPLACE, s2, XML_SCHEMA_WHITESPACE_COLLAPSE) != 0);
    CHECK("typ-2.21 collapse vs replace (reverse order)",
          xmlSchemaCompareValuesWhtsp(s2, XML_SCHEMA_WHITESPACE_COLLAPSE, s1, XML_SCHEMA_WHITESPACE_COLLAPSE) == 0 &&
          xmlSchemaCompareValuesWhtsp(s2, XML_SCHEMA_WHITESPACE_REPLACE, s1, XML_SCHEMA_WHITESPACE_REPLACE) != 0);
    xmlSchemaFreeValue(s1); xmlSchemaFreeValue(s2);
    /* invalid lexical forms */
    int bad = 0;
    struct { xmlSchemaValType t; const char *s; } B[] = {
        {XML_SCHEMAS_DATETIME, "2000-13-01T00:00:00"}, {XML_SCHEMAS_DATE, "2001-02-29"}, {XML_SCHEMAS_TIME, "24:00:01"},
        {XML_SCHEMAS_DURATION, "P"}, {XML_SCHEMAS_DURATION, "P1S"}, {XML_SCHEMAS_GYEAR, "0000"}, {XML_SCHEMAS_HEXBINARY, "ABC"},
        {XML_SCHEMAS_BASE64BINARY, "A==="}, {XML_SCHEMAS_BYTE, "128"}, {XML_SCHEMAS_UBYTE, "-1"}, {XML_SCHEMAS_BOOLEAN, "yes"},
        {XML_SCHEMAS_DECIMAL, "1e2"}, {XML_SCHEMAS_FLOAT, "1.0.0"}, {XML_SCHEMAS_LANGUAGE, "toolongsubtag1"},
        {XML_SCHEMAS_NCNAME, "a:b"}, {XML_SCHEMAS_NMTOKEN, "a b"}, {XML_SCHEMAS_DATETIME, "2000-01-01T00:00:00+15:00"},
    };
    int nbd = (int) (sizeof B / sizeof *B);
    for (int i = 0; i < nbd; i++) {
        xmlSchemaValPtr v = NULL;
        if (xmlSchemaValPredefTypeNode(xmlSchemaGetBuiltInType(B[i].t), BAD_CAST B[i].s, &v, NULL) != 0) bad++;
        else printf("info: accepted %s\n", B[i].s);
        xmlSchemaFreeValue(v);
    }
    CHECK("typ-3.0 invalid lexical forms are rejected", bad == nbd);
    xmlSchemaCleanupTypes();
#else
    GEN_SKIP("typ-*", "needs SCHEMAS");
#endif

    /* 4.x URI serialization (xmlSaveUri) of URIs built field by field */
    xmlURIPtr u = xmlCreateURI();
    u->scheme = (char *) xmlStrdup(BAD_CAST "http");
    u->user = (char *) xmlStrdup(BAD_CAST "us er:pw");
    u->server = (char *) xmlStrdup(BAD_CAST "example.org");
    u->port = 8080;
    u->path = (char *) xmlStrdup(BAD_CAST "/a b/c%/\xc3\xa9");
    u->query_raw = (char *) xmlStrdup(BAD_CAST "q=1&r=a%20b");
    u->fragment = (char *) xmlStrdup(BAD_CAST "frag ment");
    xmlChar *out = xmlSaveUri(u);
    printf("info: saved %s\n", out ? (char *) out : "NULL");
    CHECK("uri-1.0 xmlSaveUri escapes space in user, path and fragment",
          out && strstr((char *) out, "us%20er:pw@example.org:8080") && strstr((char *) out, "/a%20b/") &&
          strstr((char *) out, "#frag%20ment") && strstr((char *) out, "?q=1&r=a%20b"));
    xmlFree(out);
    xmlFreeURI(u);
    u = xmlCreateURI();
    u->scheme = (char *) xmlStrdup(BAD_CAST "urn");
    u->opaque = (char *) xmlStrdup(BAD_CAST "isbn:0 451");
    out = xmlSaveUri(u);
    CHECK("uri-1.1 opaque URI", out && !strncmp((char *) out, "urn:isbn:0", 10));
    xmlFree(out); xmlFreeURI(u);
    u = xmlCreateURI();
    u->server = (char *) xmlStrdup(BAD_CAST "::1");
    u->scheme = (char *) xmlStrdup(BAD_CAST "http");
    u->path = (char *) xmlStrdup(BAD_CAST "/x");
    u->query = (char *) xmlStrdup(BAD_CAST "a b");
    out = xmlSaveUri(u);
    /* CHARACTERIZATION: xmlSaveUri writes the server field as it is; brackets for an IPv6
     * literal must already be in the field (the URI parser keeps them there). */
    CHECK("uri-1.2 server written as given, query escaped (characterization)",
          out && strstr((char *) out, "http://::1/x") && strstr((char *) out, "a%20b"));
    xmlFree(out); xmlFreeURI(u);
    u = xmlCreateURI();
    u->path = (char *) xmlStrdup(BAD_CAST "rel:ative/path");
    out = xmlSaveUri(u);
    CHECK("uri-1.3 relative path with a colon in the first segment is escaped", out && strncmp((char *) out, "rel:", 4) != 0);
    xmlFree(out); xmlFreeURI(u);
    /* parse / re-serialize round trip for many URI forms */
    const char *URIS[] = {"http://u@h:1/p?q#f", "ftp://[2001:db8::7]/c=GB?objectClass?one", "mailto:John.Doe@example.com",
                          "news:comp.infosystems.www.servers.unix", "tel:+1-816-555-1212", "telnet://192.0.2.16:80/",
                          "file:///etc/hosts", "//host/only",
                          "../../up?x", "?query-only", "#frag-only", "a/./b/../c", 
                          "http://[v1.fe80::a+en1]/", "http://256.0.0.1/", "http://h/p;params?q", "x-y+z.1:opaque"};
    int rt = 0;
    for (unsigned i = 0; i < sizeof URIS / sizeof *URIS; i++) {
        xmlURIPtr p = xmlParseURI(URIS[i]);
        xmlChar *s = p ? xmlSaveUri(p) : NULL;
        if (s && !strcmp((char *) s, URIS[i])) rt++;
        else printf("info: round trip %s -> %s\n", URIS[i], s ? (char *) s : "(parse error)");
        xmlFree(s); xmlFreeURI(p);
    }
    /* CHARACTERIZATION: in a URI without authority, xmlSaveUri percent-encodes ':' in
     * the path, although RFC 3986 allows it there (path-rootless). */
    { xmlURIPtr p = xmlParseURI("urn:oasis:names:tc:x"); xmlChar *s2 = p ? xmlSaveUri(p) : NULL;
      CHECK("uri-1.3b urn path colons come back as %3A (characterization)", s2 && !strcmp((char *) s2, "urn:oasis%3Anames%3Atc%3Ax"));
      xmlFree(s2); xmlFreeURI(p); }
    CHECK("uri-1.4 parse + save round-trips RFC 3986 example URIs", rt == (int) (sizeof URIS / sizeof *URIS));
    xmlChar *rel = xmlBuildRelativeURI(BAD_CAST "http://h/a/b/c/d.xml", BAD_CAST "http://h/a/x/y.xml");
    CHECK("uri-1.5 xmlBuildRelativeURI walks up", rel && !strcmp((char *) rel, "../b/c/d.xml"));
    xmlFree(rel);
    rel = xmlBuildRelativeURI(BAD_CAST "http://other/a", BAD_CAST "http://h/a");
    CHECK("uri-1.6 different host: absolute URI returned", rel && !strcmp((char *) rel, "http://other/a"));
    xmlFree(rel);
    rel = xmlBuildRelativeURI(BAD_CAST "/a/b c", BAD_CAST "/a/");
    CHECK("uri-1.7 relative result is escaped", rel && !strcmp((char *) rel, "b%20c"));
    xmlFree(rel);
    xmlChar *esc = xmlURIEscape(BAD_CAST "http://u@h:8/p/q?x=1#f");
    CHECK("uri-1.8 xmlURIEscape keeps a URI that needs no escaping", esc && !strcmp((char *) esc, "http://u@h:8/p/q?x=1#f"));
    xmlFree(esc);
    /* CHARACTERIZATION: xmlURIEscape first parses its argument, so a string with spaces
     * (which is not a URI) gives NULL instead of an escaped URI. */
    esc = xmlURIEscape(BAD_CAST "http://h/a b");
    CHECK("uri-1.8b xmlURIEscape of a string with a space returns NULL (characterization)", esc == NULL);
    xmlFree(esc);
    xmlChar *canon2 = xmlCanonicPath(BAD_CAST "/tmp/a b");
    CHECK("uri-1.9 xmlCanonicPath of an absolute file path", canon2 != NULL);
    xmlFree(canon2);

#ifdef LIBXML_WRITER_ENABLED
    /* 5.x writer: a complete DTD */
    xmlBufferPtr b = xmlBufferCreate();
    xmlTextWriterPtr wr = xmlNewTextWriterMemory(b, 0);
    xmlTextWriterSetIndent(wr, 1);
    xmlTextWriterStartDocument(wr, "1.0", "UTF-8", "no");
    xmlTextWriterStartDTD(wr, BAD_CAST "r", BAD_CAST "-//T//DTD R//EN", BAD_CAST "r.dtd");
    xmlTextWriterWriteDTDElement(wr, BAD_CAST "r", BAD_CAST "(a|b)*");
    xmlTextWriterStartDTDElement(wr, BAD_CAST "a"); xmlTextWriterWriteString(wr, BAD_CAST "(#PCDATA)"); xmlTextWriterEndDTDElement(wr);
    xmlTextWriterWriteDTDAttlist(wr, BAD_CAST "a", BAD_CAST "id ID #IMPLIED");
    xmlTextWriterStartDTDAttlist(wr, BAD_CAST "b"); xmlTextWriterWriteString(wr, BAD_CAST "k (x|y) 'x'"); xmlTextWriterEndDTDAttlist(wr);
    xmlTextWriterWriteDTDInternalEntity(wr, 0, BAD_CAST "ie", BAD_CAST "internal");
    xmlTextWriterWriteDTDInternalEntity(wr, 1, BAD_CAST "pe", BAD_CAST "param");
    xmlTextWriterWriteDTDExternalEntity(wr, 0, BAD_CAST "ee", BAD_CAST "-//T//ENT E//EN", BAD_CAST "e.xml", NULL);
    xmlTextWriterWriteDTDExternalEntity(wr, 0, BAD_CAST "ue", NULL, BAD_CAST "u.gif", BAD_CAST "gif");
    xmlTextWriterWriteDTDExternalEntity(wr, 1, BAD_CAST "xpe", NULL, BAD_CAST "p.ent", NULL);
    xmlTextWriterWriteDTDEntity(wr, 0, BAD_CAST "de", NULL, NULL, NULL, BAD_CAST "via WriteDTDEntity");
    xmlTextWriterStartDTDEntity(wr, 0, BAD_CAST "se"); xmlTextWriterWriteString(wr, BAD_CAST "started"); xmlTextWriterEndDTDEntity(wr);
    xmlTextWriterWriteDTDNotation(wr, BAD_CAST "gif", BAD_CAST "-//T//NOTATION GIF//EN", NULL);
    xmlTextWriterWriteDTDNotation(wr, BAD_CAST "png", NULL, BAD_CAST "png.exe");
    xmlTextWriterWriteDTDNotation(wr, BAD_CAST "both", BAD_CAST "-//B//EN", BAD_CAST "b.exe");
    xmlTextWriterEndDTD(wr);
    xmlTextWriterStartElement(wr, BAD_CAST "r");
    xmlTextWriterStartAttributeNS(wr, BAD_CAST "p", BAD_CAST "at", BAD_CAST "urn:p");
    xmlTextWriterWriteString(wr, BAD_CAST "v<&\"");
    xmlTextWriterEndAttribute(wr);
    xmlTextWriterWriteElement(wr, BAD_CAST "a", BAD_CAST "&ie;");
    xmlTextWriterStartCDATA(wr); xmlTextWriterWriteString(wr, BAD_CAST "c"); xmlTextWriterEndCDATA(wr);
    xmlTextWriterEndDocument(wr);
    xmlFreeTextWriter(wr);
    const char *dtdtxt = (const char *) xmlBufferContent(b);
    CHECK("wr4-1.0 DTD header with public and system id", strstr(dtdtxt, "<!DOCTYPE r") && strstr(dtdtxt, "PUBLIC \"-//T//DTD R//EN\"") && strstr(dtdtxt, "\"r.dtd\" ["));
    CHECK("wr4-1.1 element and attlist declarations", strstr(dtdtxt, "<!ELEMENT a (#PCDATA)>") && strstr(dtdtxt, "<!ATTLIST b k (x|y) 'x'>"));
    CHECK("wr4-1.2 internal, parameter, external and unparsed entities",
          strstr(dtdtxt, "<!ENTITY ie \"internal\">") && strstr(dtdtxt, "<!ENTITY % pe \"param\">") &&
          strstr(dtdtxt, "NDATA gif") && strstr(dtdtxt, "<!ENTITY % xpe SYSTEM \"p.ent\">"));
    CHECK("wr4-1.3 notations", strstr(dtdtxt, "<!NOTATION png SYSTEM \"png.exe\">") && strstr(dtdtxt, "<!NOTATION both PUBLIC \"-//B//EN\" \"b.exe\">"));
    xmlDocPtr back = xmlReadMemory(dtdtxt, (int) strlen(dtdtxt), "w.xml", NULL, 0);
    CHECK("wr4-1.4 the written document with its DTD parses again", back && back->intSubset);
    xmlFreeDoc(back);
    xmlBufferFree(b);
    /* writer misuse is reported */
    b = xmlBufferCreate();
    wr = xmlNewTextWriterMemory(b, 0);
    CHECK("wr4-1.5 EndElement without a start fails", xmlTextWriterEndElement(wr) < 0);
    CHECK("wr4-1.6 EndDTDElement outside a DTD fails", xmlTextWriterEndDTDElement(wr) < 0);
    CHECK("wr4-1.7 DTD after the root element fails",
          xmlTextWriterStartElement(wr, BAD_CAST "r") >= 0 && xmlTextWriterStartDTD(wr, BAD_CAST "r", NULL, NULL) < 0);
    xmlFreeTextWriter(wr);
    xmlBufferFree(b);
#else
    GEN_SKIP("wr4-*", "needs WRITER");
#endif

#ifdef LIBXML_READER_ENABLED
    /* 6.x reader attribute navigation */
    const char *rx = "<r xmlns='urn:d' xmlns:p='urn:p' a='1' p:b='2'><e c='3'/>&#65;</r>";
    xmlTextReaderPtr r = xmlReaderForMemory(rx, (int) strlen(rx), "r.xml", NULL, 0);
    xmlTextReaderRead(r);
    CHECK("rd4-1.0 attribute count includes namespace declarations", xmlTextReaderAttributeCount(r) == 4);
    xmlChar *v = xmlTextReaderGetAttribute(r, BAD_CAST "a");
    CHECK("rd4-1.1 GetAttribute by name", v && !strcmp((char *) v, "1")); xmlFree(v);
    v = xmlTextReaderGetAttribute(r, BAD_CAST "p:b");
    CHECK("rd4-1.2 GetAttribute by qualified name", v && !strcmp((char *) v, "2")); xmlFree(v);
    v = xmlTextReaderGetAttribute(r, BAD_CAST "xmlns:p");
    CHECK("rd4-1.3 GetAttribute of a namespace declaration", v && !strcmp((char *) v, "urn:p")); xmlFree(v);
    v = xmlTextReaderGetAttributeNs(r, BAD_CAST "b", BAD_CAST "urn:p");
    CHECK("rd4-1.4 GetAttributeNs", v && !strcmp((char *) v, "2")); xmlFree(v);
    v = xmlTextReaderGetAttributeNo(r, 0);
    CHECK("rd4-1.5 GetAttributeNo(0) is a namespace declaration", v != NULL); xmlFree(v);
    CHECK("rd4-1.6 GetAttributeNo out of range is NULL", xmlTextReaderGetAttributeNo(r, 9) == NULL);
    CHECK("rd4-1.7 MoveToAttribute by qualified name", xmlTextReaderMoveToAttribute(r, BAD_CAST "p:b") == 1);
    xmlChar *nm = xmlTextReaderName(r);
    CHECK("rd4-1.8 Name of an attribute node", nm && !strcmp((char *) nm, "p:b")); xmlFree(nm);
    CHECK("rd4-1.9 ReadAttributeValue gives a text node", xmlTextReaderReadAttributeValue(r) == 1 &&
          xmlTextReaderNodeType(r) == XML_READER_TYPE_TEXT);
    xmlChar *val2 = xmlTextReaderValue(r);
    CHECK("rd4-1.10 Value of that text node", val2 && !strcmp((char *) val2, "2")); xmlFree(val2);
    CHECK("rd4-1.11 MoveToAttribute xmlns:p", xmlTextReaderMoveToAttribute(r, BAD_CAST "xmlns:p") == 1);
    nm = xmlTextReaderName(r);
    CHECK("rd4-1.12 Name of a namespace declaration", nm && !strcmp((char *) nm, "xmlns:p")); xmlFree(nm);
    CHECK("rd4-1.13 MoveToAttribute xmlns (default)", xmlTextReaderMoveToAttribute(r, BAD_CAST "xmlns") == 1);
    CHECK("rd4-1.14 MoveToAttributeNs", xmlTextReaderMoveToAttributeNs(r, BAD_CAST "b", BAD_CAST "urn:p") == 1);
    CHECK("rd4-1.15 MoveToAttributeNs for xmlns namespace", xmlTextReaderMoveToAttributeNs(r, BAD_CAST "p", BAD_CAST "http://www.w3.org/2000/xmlns/") == 1);
    CHECK("rd4-1.16 MoveToAttribute of a missing name returns 0", xmlTextReaderMoveToAttribute(r, BAD_CAST "zz") == 0);
    CHECK("rd4-1.17 MoveToAttributeNo / First / Next / Element",
          xmlTextReaderMoveToAttributeNo(r, 3) == 1 && xmlTextReaderMoveToFirstAttribute(r) == 1 &&
          xmlTextReaderMoveToNextAttribute(r) == 1 && xmlTextReaderMoveToElement(r) == 1);
    nm = xmlTextReaderName(r);
    CHECK("rd4-1.18 Name of the element again", nm && !strcmp((char *) nm, "r")); xmlFree(nm);
    xmlTextReaderRead(r);
    xmlTextReaderRead(r);
    nm = xmlTextReaderName(r);
    CHECK("rd4-1.19 Name of a text node is #text", nm && !strcmp((char *) nm, "#text")); xmlFree(nm);
    xmlFreeTextReader(r);
    /* NextTree / walker over a document */
    xmlDocPtr wd = xmlReadMemory("<r><a><b/></a><!--c--><?p d?></r>", 33, "w.xml", NULL, 0);
    r = xmlReaderWalker(wd);
    int nodes = 0;
    while (xmlTextReaderRead(r) == 1) {
        nodes++;
        nm = xmlTextReaderName(r); xmlFree(nm);
        xmlTextReaderConstValue(r);
    }
    CHECK("rd4-2.0 walker visits elements, comment and PI (and end tags)", nodes >= 6);
    xmlFreeTextReader(r);
    xmlFreeDoc(wd);
    /* xmlReaderNewMemory / NewDoc / NewFile reuse one reader */
    r = xmlReaderForMemory("<x/>", 4, "x.xml", NULL, 0);
    while (xmlTextReaderRead(r) == 1) {}
    CHECK("rd4-3.0 xmlReaderNewMemory reuses a reader", xmlReaderNewMemory(r, "<y a='1'/>", 10, "y.xml", NULL, 0) == 0 &&
          xmlTextReaderRead(r) == 1 && !strcmp((const char *) xmlTextReaderConstName(r), "y"));
    xmlDocPtr nd = xmlReadMemory("<z/>", 4, "z.xml", NULL, 0);
    CHECK("rd4-3.1 xmlReaderNewWalker", xmlReaderNewWalker(r, nd) == 0 && xmlTextReaderRead(r) == 1);
    gen_write("f.xml", "<f/>");
    CHECK("rd4-3.2 xmlReaderNewFile", xmlReaderNewFile(r, "f.xml", NULL, 0) == 0 && xmlTextReaderRead(r) == 1);
    CHECK("rd4-3.3 xmlReaderNewDoc", xmlReaderNewDoc(r, BAD_CAST "<g/>", "g.xml", NULL, 0) == 0 && xmlTextReaderRead(r) == 1);
    xmlFreeTextReader(r);
    xmlFreeDoc(nd);
    remove("f.xml");
#else
    GEN_SKIP("rd4-*", "needs READER");
#endif
    GEN_DONE("gen_cov4_misc");
}
