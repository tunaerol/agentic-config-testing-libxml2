/* ZLIB x THREADS: concurrent reading of gzip-compressed files. */
#include "gen_common.h"
#ifdef LIBXML_THREAD_ENABLED
#include <pthread.h>
#endif

#if defined(LIBXML_ZLIB_ENABLED) && defined(LIBXML_THREAD_ENABLED)
#define NT 8
static int ok[NT];
static void *worker(void *arg) {
    long i = (long) arg;
    char name[32]; sprintf(name, "zt%ld.xml.gz", i % 4);
    for (int k = 0; k < 50; k++) {
        xmlDocPtr d = xmlReadFile(name, NULL, XML_PARSE_UNZIP);
        xmlNodePtr r = d ? xmlDocGetRootElement(d) : NULL;
        xmlChar *n = r ? xmlGetProp(r, BAD_CAST "n") : NULL;
        if (n && atoi((char *) n) == i % 4 && xmlChildElementCount(r) == 500) ok[i]++;
        xmlFree(n); xmlFreeDoc(d);
    }
    return NULL;
}
#endif

int main(void) {
#if defined(LIBXML_ZLIB_ENABLED) && defined(LIBXML_THREAD_ENABLED)
    xmlInitParser();
    static char buf[20000];
    for (int f = 0; f < 4; f++) {
        sprintf(buf, "<r n='%d'>", f);
        for (int i = 0; i < 500; i++) strcat(buf, "<e/>");
        strcat(buf, "</r>");
        char name[32]; sprintf(name, "zt%d.xml.gz", f);
        gen_write_gz(name, buf);
    }
    pthread_t t[NT];
    for (long i = 0; i < NT; i++) pthread_create(&t[i], NULL, worker, (void *) i);
    for (int i = 0; i < NT; i++) pthread_join(t[i], NULL);
    int all = 1;
    for (int i = 0; i < NT; i++) all &= ok[i] == 50;
    CHECK("zlib_threads-1.1 8 threads x 50 reads of 4 gz files", all);
    for (int f = 0; f < 4; f++) { char name[32]; sprintf(name, "zt%d.xml.gz", f); remove(name); }
#else
    GEN_SKIP("zlib_threads-*", "needs ZLIB and THREADS");
#endif
    GEN_DONE("gen_zlib_threads");
}
