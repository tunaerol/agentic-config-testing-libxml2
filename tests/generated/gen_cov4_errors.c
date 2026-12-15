/* Round 4, coverage-directed: parser error reporting (error.c, parser.c error paths).
 *
 * Gap: error.c xmlErrString (255 uncovered lines: one message per error code),
 * xmlFormatError (45), and the error branches of parser.c. Each input below
 * breaks one well-formedness or namespace rule of XML 1.0 / Namespaces in XML,
 * so each one exercises a different error code and message.
 *
 * Oracle: XML 1.0 (5th ed.) well-formedness constraints and Namespaces in XML 1.0:
 * a not-well-formed input must be rejected (xmlReadMemory returns NULL) and
 * an error must be reported (xmlGetLastError / xmlCtxtGetLastError, xmlerror.h).
 */
#include "gen_common.h"
#include <libxml/parserInternals.h>
#include <unistd.h>

/* Not well-formed: must be rejected. */
static const char *BAD[] = {
    "",                                   /* empty document */
    "   ",                                /* only whitespace */
    "<",                                  /* unfinished start tag */
    "<r",                                 /* missing '>' */
    "<r>",                                /* missing end tag */
    "<r></s>",                            /* mismatched end tag */
    "<r><a></r>",                         /* unclosed child */
    "</r>",                               /* end tag first */
    "<r/><s/>",                           /* two root elements */
    "text<r/>",                           /* text before root */
    "<r/>text",                           /* text after root */
    "<1r/>",                              /* invalid name start */
    "<r a='1' a='2'/>",                   /* duplicate attribute */
    "<r a=1/>",                           /* unquoted attribute */
    "<r a/>",                             /* attribute without value */
    "<r a='<'/>",                         /* '<' in attribute value */
    "<r a='1'b='2'/>",                    /* no space between attributes */
    "<r a='&'/>",                         /* bare '&' in attribute */
    "<r>&</r>",                           /* bare '&' in content */
    "<r>&undefined;</r>",                 /* undefined entity */
    "<r>&#0;</r>",                        /* invalid char reference */
    "<r>&#xD800;</r>",                    /* surrogate char reference */
    "<r>&#x110000;</r>",                  /* out of range */
    "<r>&#xZZ;</r>",                      /* malformed hex reference */
    "<r>&#12a;</r>",                      /* malformed decimal reference */
    "<r>]]></r>",                         /* ']]>' in content */
    "<r><!-- a -- b --></r>",             /* '--' in comment */
    "<r><!-- unterminated </r>",          /* unterminated comment */
    "<r><![CDATA[ x </r>",                /* unterminated CDATA */
    "<r><?pi unterminated </r>",          /* unterminated PI */
    "<r><?xml version='1.0'?></r>",       /* reserved PI target */
    "<?xml version='1.0'?><?xml version='1.0'?><r/>", /* second XML declaration */
    "<?xml version='2.0' encoding='UTF-8' standalone='maybe'?><r/>", /* bad standalone */
    "<?xml encoding='UTF-8'?><r/>",       /* version missing */
    "<?xml version='1.0' encoding='U@F'?><r/>", /* bad encoding name */
    "<?xml version='1.0' standalone='yes' encoding='UTF-8'?><r/>", /* wrong order */
    "<?xml version=\"1.0\"?\n><r/>",      /* broken XML declaration end */
    " <?xml version='1.0'?><r/>",         /* XML declaration not at start */
    "<!DOCTYPE r [<!ELEMENT r ANY>]><!DOCTYPE r><r/>", /* two DOCTYPEs */
    "<!DOCTYPE r [<!ELEMENT r (a,|b)>]><r/>",     /* bad content model */
    "<!DOCTYPE r [<!ELEMENT r (a|b,c)>]><r/>",    /* mixed separators */
    "<!DOCTYPE r [<!ELEMENT r (#PCDATA|a)>]><r/>",/* mixed content needs '*' */
    "<!DOCTYPE r [<!ELEMENT r EMPTY ANY>]><r/>",  /* junk after content spec */
    "<!DOCTYPE r [<!ELEMENT r>]><r/>",            /* missing content spec */
    "<!DOCTYPE r [<!ATTLIST r a CDATA>]><r/>",    /* missing default */
    "<!DOCTYPE r [<!ATTLIST r a (x|) 'x'>]><r/>", /* empty enumeration value */
    "<!DOCTYPE r [<!ATTLIST r a NOTATION (n 'x'>]><r/>", /* broken notation type */
    "<!DOCTYPE r [<!ATTLIST r a BOGUS #IMPLIED>]><r/>", /* unknown attribute type */
    "<!DOCTYPE r [<!ENTITY e 'unterminated>]><r/>",     /* unterminated literal */
    "<!DOCTYPE r [<!ENTITY e SYSTEM>]><r/>",            /* SYSTEM without literal */
    "<!DOCTYPE r [<!ENTITY e PUBLIC 'p'>]><r/>",        /* PUBLIC without system id */
    "<!DOCTYPE r [<!ENTITY e PUBLIC 'bad\"char' 's'>]><r/>", /* bad pubid char */
    "<!DOCTYPE r [<!ENTITY e '<a>'>]><r>&e;</r>",       /* entity not well-balanced */
    "<!DOCTYPE r [<!ENTITY e '&e;'>]><r>&e;</r>",       /* recursive entity */
    "<!DOCTYPE r [<!ENTITY a '&b;'><!ENTITY b '&a;'>]><r>&a;</r>", /* indirect recursion */
    "<!DOCTYPE r [<!ENTITY e SYSTEM 'x.txt' NDATA n>]><r>&e;</r>", /* unparsed entity ref */
    "<!DOCTYPE r [<!ENTITY e '1'>]><r a='&e'/>",        /* missing ';' */
    "<!DOCTYPE r [<!ENTITY e SYSTEM 'x.xml'>]><r a='&e;'/>", /* external entity in attr */
    "<!DOCTYPE r [<!ENTITY % p 'x'> %p; ]><r/>",        /* PE text in internal subset */
    "<!DOCTYPE r [<!ENTITY % p '<!ELEMENT r ANY>'><!ELEMENT a (%p;)>]><r/>", /* PE in markup decl */
    "<!DOCTYPE r [<!NOTATION n>]><r/>",                 /* notation without id */
    "<!DOCTYPE r [<![INCLUDE[ <!ELEMENT r ANY> ]]>]><r/>", /* conditional section in internal subset */
    "<!DOCTYPE r [<!-- unterminated ]><r/>",            /* unterminated comment in DTD */
    "<!DOCTYPE r [<!BOGUS>]><r/>",                      /* unknown declaration */
    "<!DOCTYPE r [<!ELEMENT r ANY>",                    /* unterminated internal subset */
    "<!DOCTYPE>",                                       /* DOCTYPE without name */
    "<!DOCTYPE r SYSTEM>",                              /* SYSTEM without literal */
    "<!DOCTYPE r PUBLIC '\x01' 's'><r/>",               /* control char in pubid */
    "<r>\x01</r>",                                      /* control char in content */
    "<r a='\x01'/>",                                    /* control char in attribute */
    "<r>\xC3\x28</r>",                                  /* invalid UTF-8 */
    "<r>\xF8\x88\x80\x80\x80</r>",                      /* 5-byte UTF-8 */
    "<r>\xED\xA0\x80</r>",                              /* UTF-8 surrogate */
    "<?xml version='1.0' encoding='ISO-8859-1'?><r>\xff</r><", /* trailing garbage */
    "<r><![CDATA[a]]]></r>x<",                          /* garbage after root */
    "<r xml:lang='en' xml:space='weird'/>x",            /* bad xml:space + trailing text */
    "<r>\n<a>\n</b>\n</r>",                             /* mismatch on another line */
};

/* Well-formed but with namespace errors or warnings: a document is returned,
 * and an error or warning is reported. */
static const char *NSERR[] = {
    "<p:r/>",                                           /* undeclared prefix */
    "<r p:a='1'/>",                                     /* undeclared attribute prefix */
    "<r xmlns:p='u' xmlns:q='u' p:a='1' q:a='2'/>",     /* same expanded attribute name */
    "<r xmlns:xml='http://wrong'/>",                    /* rebinding xml */
    "<r xmlns:p=''/>",                                  /* undeclaring a prefix (NS 1.0) */
    "<r xmlns:xmlns='u'/>",                             /* declaring xmlns */
    "<r xmlns:p='http://www.w3.org/XML/1998/namespace'/>", /* binding the xml namespace */
    "<r xmlns='rel/uri'/>",                             /* relative namespace URI (warning) */
    "<r xml:space='weird'/>",                           /* bad xml:space value */
    "<!DOCTYPE r [ %undefined; ]><r/>",  /* undefined PE: WFC does not apply once the
                                            internal subset has a PE reference, so only an error */
    "<r xmlns:='u'/>",                   /* empty prefix: well-formed XML 1.0, namespace error */
    "<r:a:b xmlns:r='u'/>",              /* two colons: well-formed XML 1.0, namespace error */
    "<:r/>",                             /* leading colon: well-formed XML 1.0, namespace error */
};

static int count_ok;
static void sink(void *ctx, const xmlError *e) { (void) ctx; if (e && e->code) count_ok++; }

int main(void) {
    gen_quiet();
    char name[64];
    int nbad = (int) (sizeof BAD / sizeof *BAD), rejected = 0, reported = 0;
    for (int i = 0; i < nbad; i++) {
        xmlParserCtxtPtr c = xmlNewParserCtxt();
        xmlCtxtSetErrorHandler(c, sink, NULL);
        count_ok = 0;
        xmlDocPtr d = xmlCtxtReadMemory(c, BAD[i], (int) strlen(BAD[i]), "bad.xml", NULL, 0);
        const xmlError *e = xmlCtxtGetLastError(c);
        if (d == NULL) rejected++;
        if (e && e->code != XML_ERR_OK && e->message && count_ok > 0) reported++;
        snprintf(name, sizeof name, "err-1.%02d not well-formed input rejected", i);
        CHECK(name, d == NULL && e && e->code != XML_ERR_OK);
        /* recovery mode must still give a tree or fail cleanly, never crash */
        xmlFreeDoc(d);
        d = xmlCtxtReadMemory(c, BAD[i], (int) strlen(BAD[i]), "bad.xml", NULL, XML_PARSE_RECOVER);
        xmlFreeDoc(d);
        xmlFreeParserCtxt(c);
    }
    printf("info: %d of %d rejected, %d reported\n", rejected, nbad, reported);
    CHECK("err-1.x every rejected input reported an error with a message", reported == nbad);

    int nns = (int) (sizeof NSERR / sizeof *NSERR);
    for (int i = 0; i < nns; i++) {
        xmlParserCtxtPtr c = xmlNewParserCtxt();
        xmlCtxtSetErrorHandler(c, sink, NULL);
        count_ok = 0;
        xmlDocPtr d = xmlCtxtReadMemory(c, NSERR[i], (int) strlen(NSERR[i]), "ns.xml", NULL, 0);
        snprintf(name, sizeof name, "err-2.%02d namespace problem reported, tree kept", i);
        CHECK(name, d != NULL && count_ok > 0);
        xmlFreeDoc(d);
        xmlFreeParserCtxt(c);
    }

    /* 3.x error object API (xmlerror.h) */
    xmlResetLastError();
    CHECK("err-3.0 xmlResetLastError clears the last error",
          xmlGetLastError() == NULL || xmlGetLastError()->code == XML_ERR_OK);
    xmlDocPtr d = xmlReadMemory("<r>", 3, "last.xml", NULL, 0);
    const xmlError *le = xmlGetLastError();
    CHECK("err-3.1 global last error set after a failed parse", d == NULL && le && le->code != XML_ERR_OK);
    CHECK("err-3.2 error domain is the parser", le && le->domain == XML_FROM_PARSER);
    CHECK("err-3.3 error records the file name and line", le && le->file && !strcmp(le->file, "last.xml") && le->line == 1);
    xmlError copy;
    memset(&copy, 0, sizeof copy);
    CHECK("err-3.4 xmlCopyError copies the error", le && xmlCopyError(le, &copy) == 0 && copy.code == le->code &&
          copy.message && !strcmp(copy.message, le->message));
    xmlResetError(&copy);
    CHECK("err-3.5 xmlResetError clears a copied error", copy.code == XML_ERR_OK && copy.message == NULL);
    CHECK("err-3.6 xmlCopyError(NULL, ...) fails", xmlCopyError(NULL, &copy) == -1);
    xmlResetLastError();

    /* 4.x the default error output (xmlFormatError): send stderr to a file and check it */
    fflush(stderr);
    FILE *saved = fdopen(dup(fileno(stderr)), "w");
    if (freopen("stderr.txt", "w", stderr)) {
        xmlSetStructuredErrorFunc(NULL, NULL);
        xmlSetGenericErrorFunc(NULL, NULL);
        xmlFreeDoc(xmlReadMemory("<r>\n<a></b>\n</r>", 16, "shown.xml", NULL, 0));
        xmlFreeDoc(xmlReadMemory("<p:r/>", 6, "ns.xml", NULL, 0));
        xmlFreeDoc(xmlReadMemory("<!DOCTYPE r [<!ELEMENT r EMPTY>]><r>x</r>", 41, "v.xml", NULL, XML_PARSE_DTDVALID));
        fflush(stderr);
        gen_quiet();
        if (saved) { dup2(fileno(saved), fileno(stderr)); fclose(saved); }
        FILE *f = fopen("stderr.txt", "r");
        char buf[4096] = {0};
        if (f) { fread(buf, 1, sizeof buf - 1, f); fclose(f); }
        CHECK("err-4.0 default handler prints file:line and 'parser error'",
              strstr(buf, "shown.xml:2: parser error") != NULL);
        CHECK("err-4.1 default handler prints the source line and a caret", strstr(buf, "^") != NULL);
        CHECK("err-4.2 namespace errors are printed as 'namespace error'", strstr(buf, "namespace error") != NULL);
        remove("stderr.txt");
    }
    GEN_DONE("gen_cov4_errors");
}
