/* Shared helpers for the LLM-generated libxml2 tests (tests/generated/).
 *
 * Every test file compiles in every configuration. Parts that need an option
 * are guarded with the same LIBXML_*_ENABLED macros libxml2's own tests use;
 * when a part is compiled out, GEN_SKIP() records it. The last line of output
 * is machine-read by scripts/run_generated.py:
 *     RESULT <file> checks=<n> failures=<n> skipped=<n>
 * Oracle: libxml2's documentation (include/libxml/*.h doc comments) unless a
 * check is marked CHARACTERIZATION (observed behaviour, no documented value).
 */
#ifndef GEN_COMMON_H
#define GEN_COMMON_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libxml/xmlversion.h>
#include <libxml/parser.h>
#include <libxml/tree.h>
#include <libxml/xmlerror.h>

static int gen_checks, gen_failures, gen_skipped;

#define CHECK(name, cond) do { \
    if (!gen_checks) setvbuf(stdout, NULL, _IONBF, 0); /* keep output if a test crashes */ \
    gen_checks++; \
    if (cond) printf("ok   %s\n", name); \
    else { gen_failures++; printf("FAIL %s  (%s:%d: %s)\n", name, __FILE__, __LINE__, #cond); } \
} while (0)

#define GEN_SKIP(name, why) do { gen_skipped++; printf("skip %s  (%s)\n", name, why); } while (0)

#define GEN_DONE(file) do { \
    xmlCleanupParser(); \
    printf("RESULT %s checks=%d failures=%d skipped=%d\n", file, gen_checks, gen_failures, gen_skipped); \
    return gen_failures ? 1 : 0; \
} while (0)

/* Write a file (plain), used to create fixtures in the current directory. */
static int gen_write(const char *path, const char *data) {
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    fwrite(data, 1, strlen(data), f);
    return fclose(f);
}

#ifdef LIBXML_ZLIB_ENABLED
#include <zlib.h>
/* Write gzip-compressed data with zlib itself (not with libxml2). */
static int gen_write_gz(const char *path, const char *data) {
    gzFile g = gzopen(path, "wb");
    if (!g) return -1;
    gzwrite(g, data, (unsigned) strlen(data));
    return gzclose(g) == Z_OK ? 0 : -1;
}
#endif

static int gen_silence(void *ctx, const char *msg, ...) { (void) ctx; (void) msg; return 0; }
static void gen_silence_s(void *ctx, const xmlError *e) { (void) ctx; (void) e; }
/* Silence libxml2's error output in the calling thread (expected errors are part of the tests). */
static void gen_quiet(void) {
    /* Initialize first: without THREADS, settings made before initialization are
     * reset by it (finding 8, gen_int_threads_off_globals.c). */
    xmlInitParser();
    xmlSetGenericErrorFunc(NULL, (xmlGenericErrorFunc) gen_silence);
    xmlSetStructuredErrorFunc(NULL, gen_silence_s);
}

#endif
