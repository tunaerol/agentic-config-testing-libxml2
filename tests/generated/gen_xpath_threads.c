/* XPATH x THREADS: one compiled XPath expression evaluated concurrently on a
 * shared read-only document, one xmlXPathContext per thread. */
#include "gen_common.h"
#ifdef LIBXML_XPATH_ENABLED
#include <libxml/xpath.h>
#endif
#ifdef LIBXML_THREAD_ENABLED
#include <pthread.h>
#endif

#if defined(LIBXML_XPATH_ENABLED) && defined(LIBXML_THREAD_ENABLED)
#define NT 8
static xmlDocPtr doc;
static xmlXPathCompExprPtr comp;
static double results[NT];
static void *worker(void *arg) {
    long i = (long) arg;
    double r = 0;
    for (int k = 0; k < 200; k++) {
        xmlXPathContextPtr c = xmlXPathNewContext(doc);
        xmlXPathObjectPtr o = xmlXPathCompiledEval(comp, c);
        r = o ? xmlXPathCastToNumber(o) : -1;
        xmlXPathFreeObject(o); xmlXPathFreeContext(c);
        if (r != 4950) break;
    }
    results[i] = r;
    return NULL;
}
#endif

int main(void) {
#if defined(LIBXML_XPATH_ENABLED) && defined(LIBXML_THREAD_ENABLED)
    char buf[4096] = "<r>";
    for (int i = 0; i < 100; i++) sprintf(buf + strlen(buf), "<v>%d</v>", i);
    strcat(buf, "</r>");
    xmlInitParser();
    doc = xmlReadMemory(buf, (int) strlen(buf), "t.xml", NULL, 0);
    comp = xmlXPathCompile(BAD_CAST "sum(/r/v[. >= 0])");
    CHECK("xpath_threads-1.0 setup", doc && comp);
    pthread_t t[NT];
    for (long i = 0; i < NT; i++) pthread_create(&t[i], NULL, worker, (void *) i);
    for (int i = 0; i < NT; i++) pthread_join(t[i], NULL);
    int same = 1;
    for (int i = 0; i < NT; i++) same &= results[i] == 4950;
    CHECK("xpath_threads-1.1 8 threads x 200 evaluations all give 4950", same);
    xmlXPathFreeCompExpr(comp); xmlFreeDoc(doc);
#else
    GEN_SKIP("xpath_threads-*", "needs XPATH and THREADS");
#endif
    GEN_DONE("gen_xpath_threads");
}
