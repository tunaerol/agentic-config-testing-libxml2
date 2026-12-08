/* VALID x THREADS: DTD validation in parallel threads; validity results and error
 * counts must stay per-context. */
#include "gen_common.h"
#ifdef LIBXML_THREAD_ENABLED
#include <pthread.h>
#endif

#if defined(LIBXML_VALID_ENABLED) && defined(LIBXML_THREAD_ENABLED)
#define NT 8
static const char good[] = "<!DOCTYPE r [<!ELEMENT r (a,b)><!ELEMENT a EMPTY><!ELEMENT b EMPTY>]><r><a/><b/></r>";
static const char bad[] = "<!DOCTYPE r [<!ELEMENT r (a,b)><!ELEMENT a EMPTY><!ELEMENT b EMPTY>]><r><b/><a/><c/></r>";
static int ok[NT];
static void count_err(void *data, const xmlError *e) { (void) e; (*(int *) data)++; }
static void *worker(void *arg) {
    long i = (long) arg;
    int first = -1;
    for (int k = 0; k < 100; k++) {
        int nerr = 0;
        xmlParserCtxtPtr c = xmlNewParserCtxt();
        xmlCtxtSetErrorHandler(c, count_err, &nerr);
        const char *src = (k + i) % 2 ? bad : good;
        xmlDocPtr d = xmlCtxtReadMemory(c, src, (int) strlen(src), "t.xml", NULL, XML_PARSE_DTDVALID);
        int want_valid = src == good;
        if (src == bad && first < 0) first = nerr;
        if (d && c->valid == want_valid && (want_valid ? nerr == 0 : nerr == first)) ok[i]++;
        xmlFreeDoc(d); xmlFreeParserCtxt(c);
    }
    return NULL;
}
#endif

int main(void) {
#if defined(LIBXML_VALID_ENABLED) && defined(LIBXML_THREAD_ENABLED)
    xmlInitParser();
    pthread_t t[NT];
    for (long i = 0; i < NT; i++) pthread_create(&t[i], NULL, worker, (void *) i);
    for (int i = 0; i < NT; i++) pthread_join(t[i], NULL);
    int all = 1;
    for (int i = 0; i < NT; i++) all &= ok[i] == 100;
    CHECK("valid_threads-1.1 8 threads x 100: validity and error counts per context", all);
#else
    GEN_SKIP("valid_threads-*", "needs VALID and THREADS");
#endif
    GEN_DONE("gen_valid_threads");
}
