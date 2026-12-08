/* Coverage round: xmlregexp.c (64%), and the automata API used by the schema
 * and DTD content models. Oracle: XML Schema Part 2, Appendix F (regular
 * expressions; a regex matches the whole value, there are no anchors), and
 * Unicode general categories / blocks for \p{..}. */
#include "gen_common.h"
#ifdef LIBXML_REGEXP_ENABLED
#include <libxml/xmlregexp.h>
#include <libxml/xmlautomata.h>
#include <sys/wait.h>
#include <unistd.h>

static void re(const char *rx, const char *value, int match) {
    xmlRegexpPtr r = xmlRegexpCompile(BAD_CAST rx);
    int rc = r ? xmlRegexpExec(r, BAD_CAST value) : -99;
    char name[200];
    snprintf(name, sizeof(name), "re /%s/ %s '%s'", rx, match ? "matches" : "rejects", value);
    CHECK(name, rc == (match ? 1 : 0));
    if (r) xmlRegFreeRegexp(r);
}
static void bad(const char *rx) {
    xmlRegexpPtr r = xmlRegexpCompile(BAD_CAST rx);
    char name[120];
    snprintf(name, sizeof(name), "re /%s/ is a syntax error", rx);
    CHECK(name, r == NULL);
    if (r) xmlRegFreeRegexp(r);
}
#endif

int main(void) {
#ifdef LIBXML_REGEXP_ENABLED
    gen_quiet();
    re("abc", "abc", 1); re("abc", "xabc", 0);                     /* implicitly anchored */
    re("a*b+c?", "bbb", 1); re("a*b+c?", "aac", 0);
    re("(ab|cd){2,3}", "abcdab", 1); re("(ab|cd){2,3}", "ab", 0); re("(ab|cd){2,3}", "abababab", 0);
    re("x{3}", "xxx", 1); re("x{2,}", "xxxxxxxx", 1); re("x{0,1}y", "y", 1);
    re("[a-z-[aeiou]]+", "bcd", 1); re("[a-z-[aeiou]]+", "bad", 0);  /* character class subtraction */
    re("[^0-9]+", "abc", 1); re("[^0-9]+", "a1", 0);
    re("\\d{3}-\\d{4}", "555-1234", 1); re("\\D", "5", 0);
    re("\\w+", "word_1", 0);   /* \w excludes punctuation (P*) incl. '_' (Pc) */
    re("\\w+", "word1", 1);
    re("\\s+", " \t\n", 1); re("\\S", " ", 0);
    re("\\i\\c*", "_x.y-1", 1); re("\\i\\c*", "1x", 0);       /* XML name characters */
    re("\\p{Lu}\\p{Ll}+", "Hello", 1); re("\\p{Lu}", "h", 0);
    re("\\P{L}+", "123!", 1); re("\\p{N}+", "\xd9\xa3\xd9\xa4", 1);   /* Arabic-Indic digits are Nd */
    re("\\p{IsBasicLatin}+", "abc", 1); re("\\p{IsBasicLatin}", "\xc3\xa9", 0);
    re("\\p{IsGreek}+", "\xce\xb1\xce\xb2", 1);
    re("\\p{Sc}", "\xe2\x82\xac", 1);                                  /* euro sign is a currency symbol */
    re("\\.\\*\\?\\+\\(\\)\\[\\]\\{\\}\\|\\\\\\^\\-", ".*?+()[]{}|\\^-", 1);
    re("[\\-a]+", "-a-", 1); re("\\n\\r\\t", "\n\r\t", 1);
    re("(a|b)*c(a|b)*", "ababcba", 1); re("((a)(b))*", "", 1);
    re(".", "\n", 0); re(".+", "any thing", 1);
    re("\xc3\xa7+", "\xc3\xa7\xc3\xa7", 1);
    /* Revised in round 1: bad("a{2,1}") was removed. libxml2 compiles it, and the Schema
     * regex grammar does not clearly forbid min > max, so there is no reliable oracle. */
    bad("[a-"); bad("(ab"); bad("\\p{Nope}"); bad("*a"); bad("a**");

    xmlRegexpPtr r = xmlRegexpCompile(BAD_CAST "a|ab");
    CHECK("re determinism a|ab", r && xmlRegexpIsDeterminist(r) == 0);
    xmlRegFreeRegexp(r);
    r = xmlRegexpCompile(BAD_CAST "ab|cd");
    CHECK("re determinism ab|cd", r && xmlRegexpIsDeterminist(r) == 1);
    /* push-mode execution with string tokens: the content-model use case */
    xmlRegFreeRegexp(r);

    /* Automaton for the content model  head, item+, tail?
     * Revised in round 1: the first version used counters (NewCounter / NewCountedTrans /
     * NewCounterTrans) wired incorrectly by the LLM, so valid sequences were rejected.
     * It now uses plain and epsilon transitions only. */
    xmlAutomataPtr am = xmlNewAutomata();
    xmlAutomataStatePtr s0 = xmlAutomataGetInitState(am);
    xmlAutomataStatePtr s1 = xmlAutomataNewTransition(am, s0, NULL, BAD_CAST "head", NULL);
    xmlAutomataStatePtr s2 = xmlAutomataNewTransition(am, s1, NULL, BAD_CAST "item", NULL);
    xmlAutomataNewTransition(am, s2, s2, BAD_CAST "item", NULL);
    xmlAutomataStatePtr s3 = xmlAutomataNewTransition(am, s2, NULL, BAD_CAST "tail", NULL);
    xmlAutomataStatePtr fin = xmlAutomataNewState(am);
    xmlAutomataNewEpsilon(am, s2, fin);
    xmlAutomataNewEpsilon(am, s3, fin);
    xmlAutomataSetFinalState(am, fin);
    xmlRegexpPtr cm = xmlAutomataCompile(am);
    CHECK("am-1 automaton compiles", cm != NULL);
    const char *seqs[][7] = {
        {"head", "item", "tail", NULL}, {"head", "item", "item", "item", NULL},
        {"head", "tail", NULL}, {"tail", NULL}, {"head", "item", "tail", "tail", NULL},
    };
    int want[] = {1, 1, 0, 0, 0};
    for (int i = 0; cm && i < 5; i++) {
        xmlRegExecCtxtPtr ex = xmlRegNewExecCtxt(cm, NULL, NULL);
        int rc = 0;
        for (int k = 0; seqs[i][k] && rc >= 0; k++) rc = xmlRegExecPushString(ex, BAD_CAST seqs[i][k], NULL);
        if (rc >= 0) rc = xmlRegExecPushString(ex, NULL, NULL);   /* end of input */
        char name[100]; snprintf(name, sizeof(name), "am-%d sequence %s", i + 2, want[i] ? "accepted" : "rejected");
        CHECK(name, want[i] ? rc == 1 : rc != 1);
        xmlRegFreeExecCtxt(ex);
    }
    if (cm) {
        xmlRegExecCtxtPtr ex = xmlRegNewExecCtxt(cm, NULL, NULL);
        xmlRegExecPushString(ex, BAD_CAST "head", NULL);
        xmlChar *vals[10]; int nbval = 10, nbneg = 0, term = 0;
        int rc = xmlRegExecNextValues(ex, &nbval, &nbneg, vals, &term);
        CHECK("am-7 next expected token after head is item", rc == 0 && nbval == 1 && strcmp((char *) vals[0], "item") == 0 && term == 0);
        xmlRegFreeExecCtxt(ex);
    }
    xmlRegFreeRegexp(cm);
    xmlFreeAutomata(am);

    /* FINDING (kept failing on purpose): a count transition (xmlAutomataNewCountTrans,
     * min 1, max 3) driven in push mode crashes with a NULL pointer dereference in
     * xmlRegExecPushStringInternal (xmlregexp.c:4048, exec->inputStack is NULL in push
     * mode). Run in a child process so the crash does not stop this file. The function is
     * marked "@deprecated Internal function, don't use." See README, finding 5.6. */
    fflush(stdout);
    pid_t pid = fork();
    if (pid == 0) {
        xmlAutomataPtr a2 = xmlNewAutomata();
        xmlAutomataStatePtr t0 = xmlAutomataGetInitState(a2);
        xmlAutomataStatePtr t1 = xmlAutomataNewTransition(a2, t0, NULL, BAD_CAST "head", NULL);
        xmlAutomataStatePtr t2 = xmlAutomataNewCountTrans(a2, t1, NULL, BAD_CAST "item", 1, 3, NULL);
        xmlAutomataSetFinalState(a2, t2);
        xmlRegexpPtr c2 = xmlAutomataCompile(a2);
        xmlRegExecCtxtPtr e2 = xmlRegNewExecCtxt(c2, NULL, NULL);
        xmlRegExecPushString(e2, BAD_CAST "head", NULL);
        int rc2 = xmlRegExecPushString(e2, BAD_CAST "item", NULL);
        _exit(rc2 < 0 ? 3 : 0);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    CHECK("am-8 push mode with a count transition does not crash", WIFEXITED(status));
#else
    GEN_SKIP("cov_regexp-*", "needs REGEXPS");
#endif
    GEN_DONE("gen_cov_regexp");
}
