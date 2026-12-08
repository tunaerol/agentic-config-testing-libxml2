/* HTML x THREADS: concurrent HTML parsing and serialization. */
#include "gen_common.h"
#ifdef LIBXML_HTML_ENABLED
#include <libxml/HTMLparser.h>
#include <libxml/HTMLtree.h>
#endif
#ifdef LIBXML_THREAD_ENABLED
#include <pthread.h>
#endif

#if defined(LIBXML_HTML_ENABLED) && defined(LIBXML_THREAD_ENABLED) && defined(LIBXML_OUTPUT_ENABLED)
#define NT 8
static const char src[] = "<TITLE>t</TITLE><P>a &amp; b<BR>c<TABLE><TR><TD>1<TD>2</TABLE>&nbsp;&copy;";
static xmlChar *ref;
static int okcount[NT];
static void *worker(void *arg) {
    long i = (long) arg;
    for (int k = 0; k < 100; k++) {
        xmlDocPtr d = htmlReadMemory(src, sizeof(src) - 1, "t.html", "UTF-8", HTML_PARSE_NOERROR);
        xmlChar *out = NULL; int len = 0;
        htmlDocDumpMemory(d, &out, &len);
        if (out && strcmp((char *) out, (char *) ref) == 0) okcount[i]++;
        xmlFree(out); xmlFreeDoc(d);
    }
    return NULL;
}
#endif

int main(void) {
#if defined(LIBXML_HTML_ENABLED) && defined(LIBXML_THREAD_ENABLED) && defined(LIBXML_OUTPUT_ENABLED)
    xmlInitParser();
    xmlDocPtr d = htmlReadMemory(src, sizeof(src) - 1, "t.html", "UTF-8", HTML_PARSE_NOERROR);
    int len = 0; htmlDocDumpMemory(d, &ref, &len); xmlFreeDoc(d);
    CHECK("html_threads-1.0 reference serialization", ref && len > 0);
    pthread_t t[NT];
    for (long i = 0; i < NT; i++) pthread_create(&t[i], NULL, worker, (void *) i);
    for (int i = 0; i < NT; i++) pthread_join(t[i], NULL);
    int all = 1;
    for (int i = 0; i < NT; i++) all &= okcount[i] == 100;
    CHECK("html_threads-1.1 8 threads x 100 parses give identical output", all);
    xmlFree(ref);
#else
    GEN_SKIP("html_threads-*", "needs HTML and THREADS");
#endif
    GEN_DONE("gen_html_threads");
}
