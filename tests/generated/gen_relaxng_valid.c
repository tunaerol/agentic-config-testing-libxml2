/* SCHEMAS (Relax NG part) x VALID: ID/IDREF checking of RELAX NG validation.
 *
 * Relax NG is built whenever SCHEMAS is on (configure.ac). Oracle: libxml2's own
 * Relax NG suite (test/relaxng/testsuite.xml, "Test of ID/IDREF") declares an IDREF
 * without a matching ID invalid. That suite runs in runsuite, which is compiled only
 * when XPATH is also on.
 * Kept failing on purpose where it fails: see README.md, finding F3.
 * Revised in round 1: the first version used the RELAX NG DTD-compatibility datatype
 * library, which libxml2 does not register, so the schema did not compile. It now uses
 * the XML Schema datatypes ID/IDREF, like libxml2's own test/relaxng/testsuite.xml. */
#include "gen_common.h"
#ifdef LIBXML_RELAXNG_ENABLED
#include <libxml/relaxng.h>
#endif

int main(void) {
#ifdef LIBXML_RELAXNG_ENABLED
    gen_quiet();
    static const char rng[] =
    "<element name='top' xmlns='http://relaxng.org/ns/structure/1.0'"
    "  datatypeLibrary='http://www.w3.org/2001/XMLSchema-datatypes'>"
    " <zeroOrMore><choice>"
    "  <element name='ref'><attribute name='id'><data type='ID'/></attribute></element>"
    "  <element name='xref'><attribute name='link'><data type='IDREF'/></attribute></element>"
    " </choice></zeroOrMore></element>";
    static const char ok[] = "<top><ref id='a'/><xref link='a'/></top>";
    static const char dangling[] = "<top><ref id='a'/><xref link='nope'/></top>";
    xmlRelaxNGParserCtxtPtr pc = xmlRelaxNGNewMemParserCtxt(rng, sizeof(rng) - 1);
    xmlRelaxNGPtr s = xmlRelaxNGParse(pc); xmlRelaxNGFreeParserCtxt(pc);
    CHECK("relaxng_valid-1.0 schema compiles", s != NULL);
    xmlRelaxNGValidCtxtPtr v = xmlRelaxNGNewValidCtxt(s);
    xmlDocPtr d1 = xmlReadMemory(ok, sizeof(ok) - 1, "ok.xml", NULL, 0);
    xmlDocPtr d2 = xmlReadMemory(dangling, sizeof(dangling) - 1, "bad.xml", NULL, 0);
    CHECK("relaxng_valid-1.1 matching IDREF is valid", xmlRelaxNGValidateDoc(v, d1) == 0);
#ifdef LIBXML_VALID_ENABLED
    CHECK("relaxng_valid-1.2 dangling IDREF is invalid", xmlRelaxNGValidateDoc(v, d2) != 0);
#else
    /* FINDING: relaxng.c:10496 wraps the final IDREF check in #ifdef LIBXML_VALID_ENABLED,
     * so without VALID the document is accepted. The expectation stays the spec's. */
    CHECK("relaxng_valid-1.2 dangling IDREF is invalid (VALID off)", xmlRelaxNGValidateDoc(v, d2) != 0);
#endif
    xmlFreeDoc(d1); xmlFreeDoc(d2); xmlRelaxNGFreeValidCtxt(v); xmlRelaxNGFree(s);
#else
    GEN_SKIP("relaxng_valid-*", "needs RELAXNG (built with SCHEMAS)");
#endif
    GEN_DONE("gen_relaxng_valid");
}
