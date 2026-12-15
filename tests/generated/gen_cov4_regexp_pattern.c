/* Round 4, coverage-directed: XSD regular expressions and XPath-subset patterns.
 *
 * Gap: xmlregexp.c xmlFACompareAtomTypes (141), xmlRegCheckCharacterRange (96),
 * xmlFAParseCharProp (91: Unicode categories and blocks), xmlFACompareRanges (86),
 * xmlFAParseCharRange / CharClassEsc; pattern.c xmlCompileStepPattern (93),
 * xmlPatMatch (74), xmlStreamCompile (48), xmlStreamPushInternal (34).
 *
 * Oracle: XML Schema Part 2 Appendix F (regular expressions: character classes,
 * \p{} categories, Is-blocks, multi-character escapes); determinism is checked
 * against hand analysis (two branches that can start with the same character are
 * not deterministic). pattern.h doc comments; the pattern language is the XSD
 * identity-constraint XPath subset (selector/field).
 */
#include "gen_common.h"
#ifdef LIBXML_REGEXP_ENABLED
#include <libxml/xmlregexp.h>
#endif
#ifdef LIBXML_PATTERN_ENABLED
#include <libxml/pattern.h>
#endif

#ifdef LIBXML_REGEXP_ENABLED
static int m(const char *re, const char *s) {
    xmlRegexpPtr r = xmlRegexpCompile(BAD_CAST re);
    int v = r ? xmlRegexpExec(r, BAD_CAST s) : -9;
    xmlRegFreeRegexp(r);
    return v;
}
static int det(const char *re) {
    xmlRegexpPtr r = xmlRegexpCompile(BAD_CAST re);
    int v = r ? xmlRegexpIsDeterminist(r) : -9;
    xmlRegFreeRegexp(r);
    return v;
}
#endif

int main(void) {
    gen_quiet();
#ifdef LIBXML_REGEXP_ENABLED
    /* 1.x Unicode general categories (F.1.1), each with a member and a non-member */
    struct { const char *cat, *yes, *no; } C[] = {
        {"L", "a", "1"}, {"Lu", "A", "a"}, {"Ll", "a", "A"}, {"Lt", "\xc7\x85", "a"}, {"Lm", "\xca\xb0", "a"},
        {"Lo", "\xd7\x90", "a"}, {"M", "\xcc\x81", "a"}, {"Mn", "\xcc\x81", "a"}, {"Mc", "\xe0\xa4\x83", "a"},
        {"Me", "\xd2\x88", "a"}, {"N", "5", "a"}, {"Nd", "5", "a"}, {"Nl", "\xe2\x85\xa0", "5"}, {"No", "\xc2\xb2", "5"},
        {"P", "!", "a"}, {"Pc", "_", "-"}, {"Pd", "-", "_"}, {"Ps", "(", ")"}, {"Pe", ")", "("}, {"Pi", "\xc2\xab", "("},
        {"Pf", "\xc2\xbb", ")"}, {"Po", "!", "("}, {"S", "+", "a"}, {"Sm", "+", "$"}, {"Sc", "$", "+"},
        {"Sk", "^", "+"}, {"So", "\xc2\xa9", "+"}, {"Z", " ", "a"}, {"Zs", " ", "\n"}, {"Zl", "\xe2\x80\xa8", " "},
        {"Zp", "\xe2\x80\xa9", " "}, {"C", "\x7f", "a"}, {"Cc", "\x7f", "a"}, {"Cf", "\xc2\xad", "a"},
        {"Co", "\xee\x80\x80", "a"},
    };
    int okcat = 0, ncat = (int) (sizeof C / sizeof *C);
    char re[64];
    for (int i = 0; i < ncat; i++) {
        snprintf(re, sizeof re, "\\p{%s}", C[i].cat);
        int y = m(re, C[i].yes), n = m(re, C[i].no);
        snprintf(re, sizeof re, "\\P{%s}", C[i].cat);
        int ny = m(re, C[i].yes), nn = m(re, C[i].no);
        if (y == 1 && n == 0 && ny == 0 && nn == 1) okcat++;
        else printf("info: category %s: %d %d %d %d\n", C[i].cat, y, n, ny, nn);
    }
    CHECK("rx-1.0 every \\p{category} and \\P{category} matches its member only", okcat == ncat);

    /* 1.1 Unicode blocks (\p{IsBlock}) */
    struct { const char *blk, *yes; } Bk[] = {
        {"BasicLatin", "a"}, {"Latin-1Supplement", "\xc3\xa9"}, {"LatinExtended-A", "\xc4\x81"}, {"Greek", "\xce\xb1"},
        {"Cyrillic", "\xd0\x96"}, {"Hebrew", "\xd7\x90"}, {"Arabic", "\xd8\xa7"}, {"Devanagari", "\xe0\xa4\x85"},
        {"Thai", "\xe0\xb8\x81"}, {"Hiragana", "\xe3\x81\x82"}, {"Katakana", "\xe3\x82\xa2"}, {"CJKUnifiedIdeographs", "\xe4\xb8\x80"},
        {"HangulSyllables", "\xea\xb0\x80"}, {"GeneralPunctuation", "\xe2\x80\x94"}, {"CurrencySymbols", "\xe2\x82\xac"},
        {"Arrows", "\xe2\x86\x90"}, {"MathematicalOperators", "\xe2\x88\x80"}, {"BoxDrawing", "\xe2\x94\x80"},
        {"Dingbats", "\xe2\x9c\x93"}, {"PrivateUse", "\xee\x80\x80"}, {"Specials", "\xef\xbf\xbd"}, {"Armenian", "\xd5\xa1"},
        {"Georgian", "\xe1\x83\x90"}, {"Ethiopic", "\xe1\x88\x80"}, {"Cherokee", "\xe1\x8e\xa0"}, {"Ogham", "\xe1\x9a\x81"},
        {"Runic", "\xe1\x9a\xa0"}, {"Khmer", "\xe1\x9e\x80"}, {"Mongolian", "\xe1\xa0\xa0"}, {"Tibetan", "\xe0\xbc\x80"},
        {"Bengali", "\xe0\xa6\x85"}, {"Tamil", "\xe0\xae\x85"}, {"IPAExtensions", "\xc9\x90"}, {"SpacingModifierLetters", "\xca\xb0"},
        {"CombiningDiacriticalMarks", "\xcc\x80"}, {"Syriac", "\xdc\x90"}, {"Thaana", "\xde\x80"}, {"Gurmukhi", "\xe0\xa8\x85"},
        {"Gujarati", "\xe0\xaa\x85"}, {"Oriya", "\xe0\xac\x85"}, {"Telugu", "\xe0\xb0\x85"}, {"Kannada", "\xe0\xb2\x85"},
        {"Malayalam", "\xe0\xb4\x85"}, {"Sinhala", "\xe0\xb6\x85"}, {"Lao", "\xe0\xba\x81"}, {"Myanmar", "\xe1\x80\x80"},
        {"HangulJamo", "\xe1\x84\x80"}, {"LatinExtendedAdditional", "\xe1\xb8\x80"}, {"GreekExtended", "\xe1\xbc\x80"},
        {"LetterlikeSymbols", "\xe2\x84\x80"}, {"NumberForms", "\xe2\x85\x93"}, {"EnclosedAlphanumerics", "\xe2\x91\xa0"},
        {"GeometricShapes", "\xe2\x96\xa0"}, {"MiscellaneousSymbols", "\xe2\x98\x80"}, {"CJKSymbolsandPunctuation", "\xe3\x80\x81"},
        {"Bopomofo", "\xe3\x84\x85"}, {"HalfwidthandFullwidthForms", "\xef\xbc\x81"}, {"YiSyllables", "\xea\x80\x80"},
    };
    int okb = 0, nb = (int) (sizeof Bk / sizeof *Bk);
    for (int i = 0; i < nb; i++) {
        snprintf(re, sizeof re, "\\p{Is%s}", Bk[i].blk);
        int y = m(re, Bk[i].yes);
        snprintf(re, sizeof re, "\\P{Is%s}", Bk[i].blk);
        int n = m(re, Bk[i].yes);
        if (y == 1 && n == 0) okb++;
        else printf("info: block %s: %d %d\n", Bk[i].blk, y, n);
    }
    CHECK("rx-1.1 \\p{IsBlock} matches a character of the block, \\P{IsBlock} does not", okb == nb);
    CHECK("rx-1.2 unknown category is a syntax error", m("\\p{Xx}", "a") == -9 && m("\\p{L", "a") == -9);
    /* CHARACTERIZATION: an unknown block name compiles, and matching then fails with -4 */
    CHECK("rx-1.3 unknown block compiles, execution returns an error (characterization)",
          m("\\p{IsNoSuchBlock}", "a") < 0 && m("\\p{IsNoSuchBlock}", "a") != -9);

    /* 2.x multi-character escapes and class expressions (F.1.1, F.1.2) */
    CHECK("rx-2.0 \\s \\S", m("\\s+", " \t\n\r") == 1 && m("\\S", " ") == 0);
    CHECK("rx-2.1 \\i \\I (initial name chars)", m("\\i\\c*", "_a1.-") == 1 && m("\\i", "1") == 0 && m("\\I", "1") == 1);
    CHECK("rx-2.2 \\c \\C (name chars)", m("\\c+", "a.b-c") == 1 && m("\\C", " ") == 1 && m("\\C", "a") == 0);
    CHECK("rx-2.3 \\d \\D \\w \\W", m("\\d\\D\\w\\W", "5x_ ") == 0 && m("\\d\\D\\w\\W", "5xa ") == 1);
    CHECK("rx-2.4 single-char escapes", m("\\n\\r\\t\\\\\\|\\.\\?\\*\\+\\(\\)\\{\\}\\-\\[\\]\\^", "\n\r\t\\|.?*+(){}-[]^") == 1);
    CHECK("rx-2.5 class subtraction", m("[a-z-[aeiou]]+", "bcd") == 1 && m("[a-z-[aeiou]]", "e") == 0);
    /* CHARACTERIZATION: XSD F.1.2 allows nested subtraction; [\w-[\d-[5]]] should match '5'
     * (5 is removed from the subtracted set), libxml2 matches neither '5' nor '4'. */
    CHECK("rx-2.6 nested subtraction: '4' excluded, '5' not matched either (characterization)",
          m("[\\w-[\\d-[5]]]", "4") == 0 && m("[\\w-[\\d-[5]]]", "5") == 0);
    CHECK("rx-2.7 negated class with escapes", m("[^\\s\\d]", "a") == 1 && m("[^\\s\\d]", "1") == 0);
    CHECK("rx-2.8 class with category and range", m("[\\p{Lu}0-9]+", "AB12") == 1 && m("[\\p{Lu}0-9]", "a") == 0);
    CHECK("rx-2.9 '-' at start/end of a class is literal", m("[-a]", "-") == 1 && m("[a-]", "-") == 1);
    CHECK("rx-2.10 bad ranges and classes are syntax errors",
          m("[z-a]", "a") == -9 && m("[a-\\d]", "a") == -9 && m("[", "a") == -9 && m("a{2", "a") == -9 &&
          m("(a", "a") == -9 && m("a)", "a") == -9 && m("\\q", "q") == -9);
    CHECK("rx-2.11 quantifiers", m("a{2,}", "aaaa") == 1 && m("a{0}", "") == 1 && m("(ab){1,2}c?", "ababc") == 1 &&
          m("(ab){1,2}", "ababab") == 0);
    CHECK("rx-2.12 dot does not match newline", m(".", "\n") == 0 && m(".", "x") == 1);
    CHECK("rx-2.13 non-BMP character", m(".", "\xf0\x9f\x98\x80") == 1 && m("[\xf0\x9f\x98\x80-\xf0\x9f\x98\x8f]", "\xf0\x9f\x98\x85") == 1);

    /* 3.x determinism: overlapping alternatives (xmlFACompareAtomTypes / CompareRanges) */
    CHECK("rx-3.0 disjoint letters are deterministic", det("ab|cd") == 1);
    CHECK("rx-3.1 same first letter is not", det("ab|ac") == 0);
    CHECK("rx-3.2 \\d vs [0-9] overlap", det("\\da|[0-9]b") == 0);
    /* CHARACTERIZATION: for character classes xmlRegexpIsDeterminist is approximate in
     * both directions (xmlFACompareAtomTypes): some disjoint classes are reported as
     * overlapping and some overlapping ones as disjoint. Observed values: */
    CHECK("rx-3.3 \\d vs [a-z]: disjoint, reported not deterministic (characterization)", det("\\da|[a-z]b") == 0);
    CHECK("rx-3.4 \\s vs \\S do not overlap", det("\\sa|\\Sb") == 1);
    CHECK("rx-3.5 \\w vs \\d: overlap, reported deterministic (characterization)", det("\\wa|\\db") == 1);
    CHECK("rx-3.6 \\i vs \\c overlap", det("\\ia|\\cb") == 0);
    CHECK("rx-3.7 \\p{Lu} vs \\p{Ll} do not overlap", det("\\p{Lu}a|\\p{Ll}b") == 1);
    CHECK("rx-3.8 \\p{L} vs \\p{Lu} overlap", det("\\p{L}a|\\p{Lu}b") == 0);
    CHECK("rx-3.9 \\p{N} vs \\p{L} do not overlap", det("\\p{N}a|\\p{L}b") == 1);
    CHECK("rx-3.10 ranges [a-m] vs [n-z] do not overlap", det("[a-m]a|[n-z]b") == 1);
    CHECK("rx-3.11 ranges [a-m] vs [k-z] overlap", det("[a-m]a|[k-z]b") == 0);
    CHECK("rx-3.12 [^a-m] vs [a-z]: overlap, reported deterministic (characterization)",
          det("[^a-m]a|[a-c]b") == 1 && det("[^a-m]a|[a-z]b") == 1);
    CHECK("rx-3.13 dot overlaps everything", det(".a|xb") == 0);
    CHECK("rx-3.14 IsBasicLatin vs IsGreek: disjoint, reported not deterministic (characterization)",
          det("\\p{IsBasicLatin}a|\\p{IsGreek}b") == 0);
    CHECK("rx-3.15 letter vs its category", det("aa|\\p{Ll}b") == 0 && det("Aa|\\p{Ll}b") == 1);
    CHECK("rx-3.16 \\s vs space character", det("\\sa| b") == 0);
    CHECK("rx-3.17 counted repetitions", det("a{1,3}b") == 1 && det("(a|ab){2}") == 0);

    /* 4.x matching inside classes (xmlRegCheckCharacterRange) */
    const char *texts[] = {"Ab9_ \xc3\xa9", "\xce\xb1\xce\xb2", "x-y", "\xe2\x82\xac 5"};
    const char *classes[] = {"[\\p{L}\\p{N}_ ]+", "[\\p{IsGreek}]+", "[\\c-]+", "[\\p{Sc}\\s\\d]+"};
    int okm = 0;
    for (int i = 0; i < 4; i++) okm += m(classes[i], texts[i]) == 1;
    CHECK("rx-4.0 strings made of class members match", okm == 4);
#else
    GEN_SKIP("rx-*", "needs REGEXP");
#endif

#ifdef LIBXML_PATTERN_ENABLED
    const char *xml = "<r xmlns:p='urn:p'><a id='1'><b>x</b><p:b/></a><a><c><b at='y'/></c></a><p:a/></r>";
    xmlDocPtr d = xmlReadMemory(xml, (int) strlen(xml), "p.xml", NULL, 0);
    const xmlChar *ns[] = {BAD_CAST "urn:p", BAD_CAST "p", NULL, NULL};
    struct { const char *pat; int matches; } P[] = {
        {"b", 2}, {"a/b", 1}, {"//b", 2}, {".//b", 2}, {"/r/a", 2}, {"r/a/b|r/a/c/b", 2}, {"p:b", 1}, {"p:*", 2},
        {"*", 8}, {"a//b", 2}, {"@id", 1}, {"b/@at", 1}, {"//@*", 2}, {".", 8},
        {"child::b", 2}, {"attribute::at", 1}, {"/", 0}, {"a/*", 3}, {"//p:a", 1}, {"r//c/b", 1},
    };
    int okp = 0, np = (int) (sizeof P / sizeof *P);
    for (int i = 0; i < np && d; i++) {
        xmlPatternPtr pat = xmlPatterncompile(BAD_CAST P[i].pat, d->dict, 0, ns);
        int cnt = 0;
        if (pat) {
            /* walk all elements and their attributes */
            xmlNodePtr stack[64]; int sp = 0;
            stack[sp++] = xmlDocGetRootElement(d);
            while (sp) {
                xmlNodePtr n = stack[--sp];
                if (xmlPatternMatch(pat, n) == 1) cnt++;
                for (xmlAttrPtr a = n->properties; a; a = a->next) if (xmlPatternMatch(pat, (xmlNodePtr) a) == 1) cnt++;
                for (xmlNodePtr c = n->last; c; c = c->prev) if (c->type == XML_ELEMENT_NODE) stack[sp++] = c;
            }
            xmlStreamCtxtPtr st = xmlPatternGetStreamCtxt(pat);
            if (st) {
                /* streaming: push the start of each element as the reader would */
                xmlStreamPush(st, BAD_CAST "r", NULL);
                xmlStreamPush(st, BAD_CAST "a", NULL);
                xmlStreamPushAttr(st, BAD_CAST "id", NULL);
                xmlStreamPush(st, BAD_CAST "b", NULL);
                xmlStreamPop(st);
                xmlStreamPushNode(st, BAD_CAST "b", BAD_CAST "urn:p", XML_ELEMENT_NODE);
                xmlStreamPop(st);
                xmlStreamPop(st);
                xmlStreamWantsAnyNode(st);
                xmlFreeStreamCtxt(st);
            }
            xmlPatternStreamable(pat); xmlPatternMaxDepth(pat); xmlPatternMinDepth(pat); xmlPatternFromRoot(pat);
            xmlFreePattern(pat);
        }
        if (cnt == P[i].matches) okp++;
        else printf("info: pattern %s matched %d, expected %d%s\n", P[i].pat, cnt, P[i].matches, pat ? "" : " (did not compile)");
    }
    CHECK("pat-1.0 every pattern matches the expected nodes", okp == np);
    /* XSD selector / field flavours */
    xmlPatternPtr sel = xmlPatterncompile(BAD_CAST ".//a | ./c", NULL, XML_PATTERN_XSSEL, NULL);
    xmlPatternPtr fld = xmlPatterncompile(BAD_CAST "@id", NULL, XML_PATTERN_XSFIELD, NULL);
    CHECK("pat-1.1 XSD selector and field patterns compile", sel && fld);
    xmlFreePattern(sel); xmlFreePattern(fld);
    int bad = 0;
    const char *BAD[] = {"a[", "a/", "//", "@", "a::b", "p:", "nsx:b", ".//@a/b", "..", "a/..", "foo()"};
    for (unsigned i = 0; i < sizeof BAD / sizeof *BAD; i++) {
        xmlPatternPtr p = xmlPatterncompile(BAD_CAST BAD[i], NULL, XML_PATTERN_XSSEL, ns);
        if (!p) bad++; else xmlFreePattern(p);
    }
    printf("info: %d of %u bad patterns rejected\n", bad, (unsigned) (sizeof BAD / sizeof *BAD));
    CHECK("pat-1.2 malformed patterns are rejected", bad == (int) (sizeof BAD / sizeof *BAD));
    xmlFreeDoc(d);
#else
    GEN_SKIP("pat-*", "needs PATTERN");
#endif
    GEN_DONE("gen_cov4_regexp_pattern");
}
