/* Round 3, option interaction: THREADS x global settings made before initialization.
 *
 * libxml2 initializes itself on first use (parser.h xmlInitParser: "Calling
 * this function is not required anymore"). Settings and handlers that a
 * program installs before its first parse must therefore survive that
 * initialization. With THREADS the global state lives in thread-local
 * storage that is set up before the setting is stored; without THREADS it
 * is one static struct that the initialization resets (globals.c
 * xmlInitGlobalsInternal -> xmlInitGlobalState). Each setting below is
 * checked in a fresh child process, so that it really is the first call.
 *
 * Oracle: parser.h, xmlerror.h (xmlSetStructuredErrorFunc,
 * xmlSetGenericErrorFunc), xmlsave.h / globals.h (xmlTreeIndentString,
 * xmlSaveNoEmptyTags), xmlversion.h (xmlHasFeature).
 */
#include "gen_common.h"
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#include <libxml/xmlsave.h>

static int hits;
static void count_s(void *ctx, const xmlError *e) { (void) ctx; (void) e; hits++; }
static void count_g(void *ctx, const char *msg, ...) { (void) ctx; (void) msg; hits++; }

/* Each case returns 1 if the setting was honoured. Runs as the first libxml2 use. */
static int case_structured(void) {
    xmlSetStructuredErrorFunc(NULL, count_s);
    xmlFreeDoc(xmlReadMemory("<r><a></r>", 10, "x.xml", NULL, 0));
    return hits > 0;
}
static int case_generic(void) {
    xmlSetGenericErrorFunc(NULL, count_g);
    xmlFreeDoc(xmlReadMemory("<r><a></r>", 10, "x.xml", NULL, 0));
    return hits > 0;
}
static int case_tree_indent(void) {
    xmlSetStructuredErrorFunc(NULL, gen_silence_s);
    xmlTreeIndentString = "\t";            /* deprecated global, still exported */
    xmlDocPtr d = xmlReadMemory("<r><a/></r>", 11, "x.xml", NULL, 0);
    xmlChar *out = NULL; int len = 0;
    xmlDocDumpFormatMemory(d, &out, &len, 1);
    int ok = out && strstr((char *) out, "\n\t<a/>") != NULL;
    xmlFree(out); xmlFreeDoc(d);
    return ok;
}
static int case_no_empty_tags(void) {
    xmlSaveNoEmptyTags = 1;                /* deprecated global, still exported */
    xmlDocPtr d = xmlReadMemory("<r><a/></r>", 11, "x.xml", NULL, 0);
    xmlChar *out = NULL; int len = 0;
    xmlDocDumpMemory(d, &out, &len);
    int ok = out && strstr((char *) out, "<a></a>") != NULL;
    xmlFree(out); xmlFreeDoc(d);
    return ok;
}

static int in_child(int (*fn)(void)) {
    fflush(stdout);
    pid_t p = fork();
    if (p == 0) {
        int fd = open("/dev/null", O_WRONLY); if (fd >= 0) { dup2(fd, 2); }
        _exit(fn() ? 0 : 1);
    }
    int st = 0;
    waitpid(p, &st, 0);
    return WIFEXITED(st) && WEXITSTATUS(st) == 0;
}

int main(void) {
    int t = in_child(case_structured);
    int g = in_child(case_generic);
    int i = in_child(case_tree_indent);
    int e = in_child(case_no_empty_tags);
    printf("info: threads=%d\n", xmlHasFeature(XML_WITH_THREAD));
    CHECK("tog-1.0 structured error handler set before first use is kept", t);
    CHECK("tog-1.1 generic error handler set before first use is kept", g);
    CHECK("tog-1.2 xmlTreeIndentString set before first use is kept", i);
    CHECK("tog-1.3 xmlSaveNoEmptyTags set before first use is kept", e);
    /* After initialization the same settings work in every build. */
    xmlInitParser();
    gen_quiet();
    hits = 0;
    xmlSetStructuredErrorFunc(NULL, count_s);
    xmlFreeDoc(xmlReadMemory("<r><a></r>", 10, "x.xml", NULL, 0));
    CHECK("tog-2.0 handler set after initialization receives errors", hits > 0);
    xmlSetStructuredErrorFunc(NULL, gen_silence_s);
    GEN_DONE("gen_int_threads_off_globals");
}
