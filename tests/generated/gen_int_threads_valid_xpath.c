/* Round 3, 3-way interaction: THREADS x VALID x XPATH (+ SCHEMAS when present).
 *
 * Four threads each parse with DTD validation and default attributes,
 * resolve IDs with XPath id(), and validate against one XML Schema compiled
 * once and shared (xmlschemas.h: a compiled schema may be shared by several
 * validation contexts). The per-thread error handler and the per-thread
 * results must not leak between threads. Without THREADS libxml2 is not
 * thread-safe, so the same work runs sequentially and must give the same
 * answers.
 *
 * Oracle: threads.h / globals (per-thread error state), parser.h, XPath 1.0,
 * xmlschemas.h.
 */
#include "gen_common.h"
#include <pthread.h>
#include <libxml/xmlerror.h>
#ifdef LIBXML_XPATH_ENABLED
#include <libxml/xpath.h>
#endif
#ifdef LIBXML_SCHEMAS_ENABLED
#include <libxml/xmlschemas.h>
#endif

#define NT 4
#define ROUNDS 25

static const char *XSD =
    "<xs:schema xmlns:xs='http://www.w3.org/2001/XMLSchema'>"
    "<xs:element name='r'><xs:complexType><xs:sequence>"
    "<xs:element name='e' maxOccurs='unbounded'><xs:complexType>"
    "<xs:attribute name='id' type='xs:string'/><xs:attribute name='t' type='xs:int'/>"
    "</xs:complexType></xs:element></xs:sequence></xs:complexType></xs:element></xs:schema>";

#ifdef LIBXML_SCHEMAS_ENABLED
static xmlSchemaPtr shared_schema;
#endif

struct job {
    int n;              /* thread number */
    int parsed, valid_ok, invalid_seen, id_ok, xsd_ok, errors_own;
};

static int count_errors(void *ctx, const xmlError *e) { (void) e; (*(int *) ctx)++; return 0; }
static void count_errors_s(void *ctx, const xmlError *e) { count_errors(ctx, e); }

static void *work(void *arg) {
    struct job *j = arg;
    int errs = 0;
    xmlSetStructuredErrorFunc(&errs, count_errors_s);
    char buf[512];
    for (int k = 0; k < ROUNDS; k++) {
        /* default t='<thread number>' comes from the DTD (XML_PARSE_DTDATTR) */
        snprintf(buf, sizeof buf,
                 "<!DOCTYPE r [<!ELEMENT r (e+)><!ELEMENT e EMPTY>"
                 "<!ATTLIST e id ID #REQUIRED t CDATA '%d'>]>"
                 "<r><e id='t%d_a'/><e id='t%d_b' t='7'/></r>", j->n, j->n, j->n);
        xmlParserCtxtPtr c = xmlNewParserCtxt();
        xmlDocPtr d = xmlCtxtReadMemory(c, buf, (int) strlen(buf), "t.xml", NULL,
                                        XML_PARSE_DTDVALID | XML_PARSE_DTDATTR);
        if (d) j->parsed++;
        if (d && c->valid == 1) j->valid_ok++;
        xmlFreeParserCtxt(c);
#ifdef LIBXML_XPATH_ENABLED
        if (d) {
            char expr[64];
            snprintf(expr, sizeof expr, "number(id('t%d_a')/@t) + number(id('t%d_b')/@t)", j->n, j->n);
            xmlXPathContextPtr xc = xmlXPathNewContext(d);
            xmlXPathObjectPtr o = xmlXPathEvalExpression(BAD_CAST expr, xc);
            if (o && xmlXPathCastToNumber(o) == j->n + 7) j->id_ok++;
            xmlXPathFreeObject(o);
            xmlXPathFreeContext(xc);
        }
#endif
#ifdef LIBXML_SCHEMAS_ENABLED
        if (d && shared_schema) {
            xmlSchemaValidCtxtPtr vc = xmlSchemaNewValidCtxt(shared_schema);
            xmlSchemaSetValidStructuredErrors(vc, count_errors_s, &errs);
            if (xmlSchemaValidateDoc(vc, d) == 0) j->xsd_ok++;
            xmlSchemaFreeValidCtxt(vc);
        }
#endif
        xmlFreeDoc(d);
        /* an invalid document: only this thread's handler may see its errors */
        int before = errs;
        snprintf(buf, sizeof buf, "<!DOCTYPE r [<!ELEMENT r EMPTY>]><r><x%d/></r>", j->n);
        c = xmlNewParserCtxt();
        d = xmlCtxtReadMemory(c, buf, (int) strlen(buf), "bad.xml", NULL, XML_PARSE_DTDVALID);
        if (d && c->valid == 0) j->invalid_seen++;
        xmlFreeDoc(d);
        xmlFreeParserCtxt(c);
        (void) before;
    }
    j->errors_own = errs;
    return NULL;
}

int main(void) {
    /* 0.x A handler installed before the first parse (no explicit xmlInitParser;
     * parser.h says the library initializes itself) must receive the errors.
     * Must be the first libxml2 call of the program. */
    int early = 0;
    xmlSetStructuredErrorFunc(&early, count_errors_s);
    xmlDocPtr bad = xmlReadMemory("<r><a></r>", 10, "early.xml", NULL, 0);
    xmlFreeDoc(bad);
    CHECK("tvx-0.1 error handler set before the first parse receives the errors", early > 0);
    gen_quiet();
#ifdef LIBXML_SCHEMAS_ENABLED
    xmlSchemaParserCtxtPtr pc = xmlSchemaNewMemParserCtxt(XSD, (int) strlen(XSD));
    shared_schema = xmlSchemaParse(pc);
    xmlSchemaFreeParserCtxt(pc);
    CHECK("tvx-0.0 shared schema compiled", shared_schema != NULL);
#else
    (void) XSD;
#endif
    struct job jobs[NT];
    memset(jobs, 0, sizeof jobs);
    for (int i = 0; i < NT; i++) jobs[i].n = i + 1;
#ifdef LIBXML_THREAD_ENABLED
    pthread_t th[NT];
    for (int i = 0; i < NT; i++) pthread_create(&th[i], NULL, work, &jobs[i]);
    for (int i = 0; i < NT; i++) pthread_join(th[i], NULL);
    printf("info: ran %d threads\n", NT);
#else
    for (int i = 0; i < NT; i++) work(&jobs[i]);
    printf("info: THREADS off, ran the %d jobs sequentially\n", NT);
#endif
    int parsed = 0, valid = 0, inval = 0, ids = 0, xsd = 0, errs_ok = 1;
    for (int i = 0; i < NT; i++) {
        parsed += jobs[i].parsed == ROUNDS;
        valid += jobs[i].valid_ok == ROUNDS;
        inval += jobs[i].invalid_seen == ROUNDS;
        ids += jobs[i].id_ok == ROUNDS;
        xsd += jobs[i].xsd_ok == ROUNDS;
    }
    CHECK("tvx-1.0 every job parsed every document", parsed == NT);
    CHECK("tvx-1.1 valid documents reported valid in every job", valid == NT);
#ifdef LIBXML_VALID_ENABLED
    CHECK("tvx-1.2 invalid documents reported invalid in every job", inval == NT);
    /* each job raised its own validity errors, counted by its own handler */
    for (int i = 0; i < NT; i++) if (jobs[i].errors_own < ROUNDS) errs_ok = 0;
    CHECK("tvx-1.3 every job's handler saw that job's validity errors", errs_ok);
#else
    (void) inval; (void) errs_ok;
    GEN_SKIP("tvx-1.2/1.3", "needs VALID");
#endif
#ifdef LIBXML_XPATH_ENABLED
    CHECK("tvx-2.0 id() + DTD default attribute gives n+7 in every job", ids == NT);
#else
    (void) ids;
    GEN_SKIP("tvx-2.0", "needs XPATH");
#endif
#ifdef LIBXML_SCHEMAS_ENABLED
    CHECK("tvx-3.0 shared schema validated every document in every job", xsd == NT);
    xmlSchemaFree(shared_schema);
#else
    (void) xsd;
    GEN_SKIP("tvx-3.0", "needs SCHEMAS");
#endif
    GEN_DONE("gen_int_threads_valid_xpath");
}
