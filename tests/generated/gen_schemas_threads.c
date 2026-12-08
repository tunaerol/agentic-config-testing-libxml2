/* SCHEMAS x THREADS: one compiled schema shared by threads, one validation context
 * per thread. */
#include "gen_common.h"
#ifdef LIBXML_SCHEMAS_ENABLED
#include <libxml/xmlschemas.h>
#endif
#ifdef LIBXML_THREAD_ENABLED
#include <pthread.h>
#endif

#if defined(LIBXML_SCHEMAS_ENABLED) && defined(LIBXML_THREAD_ENABLED)
#define NT 8
static xmlSchemaPtr schema;
static int good_ok[NT], bad_ok[NT];
static const char good[] = "<p><x>1</x><x>2</x></p>";
static const char bad[] = "<p><x>1</x><x>two</x></p>";
static void *worker(void *arg) {
    long i = (long) arg;
    gen_quiet();   /* error handlers are per thread */
    for (int k = 0; k < 100; k++) {
        xmlSchemaValidCtxtPtr v = xmlSchemaNewValidCtxt(schema);
        xmlDocPtr g = xmlReadMemory(good, sizeof(good) - 1, "g.xml", NULL, 0);
        xmlDocPtr b = xmlReadMemory(bad, sizeof(bad) - 1, "b.xml", NULL, 0);
        good_ok[i] += xmlSchemaValidateDoc(v, g) == 0;
        bad_ok[i] += xmlSchemaValidateDoc(v, b) > 0;
        xmlFreeDoc(g); xmlFreeDoc(b); xmlSchemaFreeValidCtxt(v);
    }
    return NULL;
}
#endif

int main(void) {
#if defined(LIBXML_SCHEMAS_ENABLED) && defined(LIBXML_THREAD_ENABLED)
    gen_quiet();
    xmlInitParser();
    static const char xsd[] =
    "<xs:schema xmlns:xs='http://www.w3.org/2001/XMLSchema'>"
    " <xs:element name='p'><xs:complexType><xs:sequence>"
    "  <xs:element name='x' type='xs:int' maxOccurs='5'/></xs:sequence></xs:complexType></xs:element>"
    "</xs:schema>";
    xmlSchemaParserCtxtPtr pc = xmlSchemaNewMemParserCtxt(xsd, sizeof(xsd) - 1);
    schema = xmlSchemaParse(pc); xmlSchemaFreeParserCtxt(pc);
    CHECK("schemas_threads-1.0 schema compiles", schema != NULL);
    pthread_t t[NT];
    for (long i = 0; i < NT; i++) pthread_create(&t[i], NULL, worker, (void *) i);
    for (int i = 0; i < NT; i++) pthread_join(t[i], NULL);
    int all = 1;
    for (int i = 0; i < NT; i++) all &= good_ok[i] == 100 && bad_ok[i] == 100;
    CHECK("schemas_threads-1.1 8 threads x 100: valid stays valid, invalid stays invalid", all);
    xmlSchemaFree(schema);
#else
    GEN_SKIP("schemas_threads-*", "needs SCHEMAS and THREADS");
#endif
    GEN_DONE("gen_schemas_threads");
}
