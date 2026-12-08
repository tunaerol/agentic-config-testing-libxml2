/* Coverage round: tree.c (51% of lines run by libxml2's own tests).
 * Oracle: the API documentation in include/libxml/tree.h, and the XML 1.0 /
 * Namespaces in XML rules for names. Serialized checks use xmlNodeDump. */
#include "gen_common.h"
#include <libxml/xmlsave.h>

static int streq_free(xmlChar *s, const char *want) { int r = s && strcmp((char *) s, want) == 0; if (!r && s) printf("     got '%s'\n", s); xmlFree(s); return r; }
static int dump_is(xmlDocPtr d, xmlNodePtr n, const char *want) {
    xmlBufferPtr b = xmlBufferCreate();
    xmlNodeDump(b, d, n, 0, 0);
    int r = strcmp((char *) xmlBufferContent(b), want) == 0;
    if (!r) printf("     dump '%s'\n", xmlBufferContent(b));
    xmlBufferFree(b);
    return r;
}

int main(void) {
    gen_quiet();
    /* 1. building and linking nodes */
    xmlDocPtr d = xmlNewDoc(BAD_CAST "1.0");
    xmlNodePtr r = xmlNewDocNode(d, NULL, BAD_CAST "r", NULL);
    xmlDocSetRootElement(d, r);
    xmlNsPtr ns = xmlNewNs(r, BAD_CAST "urn:a", BAD_CAST "a");
    xmlNodePtr c1 = xmlNewChild(r, NULL, BAD_CAST "c1", BAD_CAST "x &amp; y");
    xmlNodePtr c2 = xmlNewTextChild(r, ns, BAD_CAST "c2", BAD_CAST "x & y");
    CHECK("cov_tree-1.1 xmlNewChild parses entity refs", streq_free(xmlNodeGetContent(c1), "x & y"));
    CHECK("cov_tree-1.2 xmlNewTextChild escapes", dump_is(d, c2, "<a:c2>x &amp; y</a:c2>"));
    xmlNodePtr c0 = xmlNewDocNode(d, NULL, BAD_CAST "c0", NULL);
    xmlAddPrevSibling(c1, c0);
    xmlNodePtr c3 = xmlNewDocNode(d, NULL, BAD_CAST "c3", NULL);
    xmlAddNextSibling(c2, c3);
    xmlNodePtr c4 = xmlNewDocNode(d, NULL, BAD_CAST "c4", NULL);
    xmlAddSibling(c0, c4);
    CHECK("cov_tree-1.3 sibling order", dump_is(d, r,
        "<r xmlns:a=\"urn:a\"><c0/><c1>x &amp; y</c1><a:c2>x &amp; y</a:c2><c3/><c4/></r>"));
    CHECK("cov_tree-1.4 element child API", xmlChildElementCount(r) == 5 &&
          xmlFirstElementChild(r) == c0 && xmlLastElementChild(r) == c4 &&
          xmlNextElementSibling(c0) == c1 && xmlPreviousElementSibling(c1) == c0);
    xmlNodePtr nc = xmlNewDocNode(d, NULL, BAD_CAST "new", NULL);
    xmlNodePtr old = xmlReplaceNode(c3, nc);
    CHECK("cov_tree-1.5 xmlReplaceNode returns old node", old == c3 && nc->prev == c2);
    xmlFreeNode(old);
    xmlUnlinkNode(c4); xmlFreeNode(c4);
    CHECK("cov_tree-1.6 unlink", xmlChildElementCount(r) == 4);
    CHECK("cov_tree-1.7 node path", streq_free(xmlGetNodePath(c2), "/r/a:c2"));

    /* 2. text handling */
    xmlNodePtr t = xmlNewDocNode(d, NULL, BAD_CAST "t", NULL);
    xmlAddChild(r, t);
    xmlNodeSetContent(t, BAD_CAST "abc");
    xmlNodeAddContent(t, BAD_CAST "def");
    xmlNodeAddContentLen(t, BAD_CAST "ghijk", 3);
    CHECK("cov_tree-2.1 add content", streq_free(xmlNodeGetContent(t), "abcdefghi"));
    xmlNodePtr tx = xmlNewDocText(d, BAD_CAST "one");
    xmlNodePtr ty = xmlNewDocText(d, BAD_CAST "two");
    xmlNodePtr holder = xmlNewChild(r, NULL, BAD_CAST "h", NULL);
    xmlAddChild(holder, tx);
    xmlNodePtr merged = xmlAddChild(holder, ty);   /* tree.h: adjacent text nodes are merged */
    CHECK("cov_tree-2.2 adjacent text merged", merged == tx && holder->children == holder->last);
    CHECK("cov_tree-2.3 merged content", streq_free(xmlNodeGetContent(holder), "onetwo"));
    xmlTextConcat(tx, BAD_CAST "333", 2);
    CHECK("cov_tree-2.4 xmlTextConcat", streq_free(xmlNodeGetContent(tx), "onetwo33"));
    xmlNodePtr cd = xmlNewCDataBlock(d, BAD_CAST "<x>", 3);
    xmlAddChild(holder, cd);
    CHECK("cov_tree-2.5 CDATA dump", dump_is(d, holder, "<h>onetwo33<![CDATA[<x>]]></h>"));
    xmlNodePtr cr = xmlNewCharRef(d, BAD_CAST "&#65;");
    CHECK("cov_tree-2.6 char ref node", cr && cr->type == XML_ENTITY_REF_NODE);
    xmlFreeNode(cr);
    xmlNodePtr blank = xmlNewDocText(d, BAD_CAST " \n\t");
    CHECK("cov_tree-2.7 blank node", xmlIsBlankNode(blank) == 1 && xmlIsBlankNode(tx) == 0);
    xmlFreeNode(blank);
    xmlNodePtr list = xmlStringGetNodeList(d, BAD_CAST "a&amp;b&lt;c");
    /* Revised in round 1 (2.8, 2.9, 8.4): the meaning of inLine was reversed. tree.h:
     * inLine=1 replaces entity references by their content, inLine=0 gives the
     * serialized (escaped) form. */
    CHECK("cov_tree-2.8 string to node list", streq_free(xmlNodeListGetString(d, list, 0), "a&amp;b&lt;c"));
    CHECK("cov_tree-2.9 node list raw string", streq_free(xmlNodeListGetString(d, list, 1), "a&b<c"));
    xmlFreeNodeList(list);

    /* 3. attributes */
    xmlNewProp(c0, BAD_CAST "k", BAD_CAST "1");
    xmlSetProp(c0, BAD_CAST "k", BAD_CAST "2");
    xmlSetNsProp(c0, ns, BAD_CAST "k", BAD_CAST "3");
    CHECK("cov_tree-3.1 set prop replaces", streq_free(xmlGetProp(c0, BAD_CAST "k"), "2"));
    CHECK("cov_tree-3.2 ns prop separate", streq_free(xmlGetNsProp(c0, BAD_CAST "k", BAD_CAST "urn:a"), "3"));
    CHECK("cov_tree-3.3 no-ns prop", streq_free(xmlGetNoNsProp(c0, BAD_CAST "k"), "2"));
    CHECK("cov_tree-3.4 has prop", xmlHasProp(c0, BAD_CAST "k") != NULL && xmlHasNsProp(c0, BAD_CAST "k", BAD_CAST "urn:a") != NULL);
    CHECK("cov_tree-3.5 unset ns prop", xmlUnsetNsProp(c0, ns, BAD_CAST "k") == 0 &&
          xmlHasNsProp(c0, BAD_CAST "k", BAD_CAST "urn:a") == NULL);
    CHECK("cov_tree-3.6 unset prop", xmlUnsetProp(c0, BAD_CAST "k") == 0 && xmlHasProp(c0, BAD_CAST "k") == NULL);
    CHECK("cov_tree-3.7 unset missing prop fails", xmlUnsetProp(c0, BAD_CAST "zz") == -1);

    /* 4. xml:lang, xml:space, xml:base inheritance */
    xmlNodeSetLang(r, BAD_CAST "tr");
    xmlNodeSetSpacePreserve(r, 1);
    xmlNodeSetBase(r, BAD_CAST "http://example.com/dir/");
    xmlNodeSetBase(c1, BAD_CAST "sub/");
    CHECK("cov_tree-4.1 inherited lang", streq_free(xmlNodeGetLang(c2), "tr"));
    CHECK("cov_tree-4.2 inherited space", xmlNodeGetSpacePreserve(c2) == 1);
    CHECK("cov_tree-4.3 base resolution", streq_free(xmlNodeGetBase(d, c1), "http://example.com/dir/sub/"));

    /* 5. namespaces */
    CHECK("cov_tree-5.1 search ns by prefix", xmlSearchNs(d, c2, BAD_CAST "a") == ns);
    CHECK("cov_tree-5.2 search ns by href", xmlSearchNsByHref(d, c0, BAD_CAST "urn:a") == ns);
    CHECK("cov_tree-5.3 unknown prefix", xmlSearchNs(d, c2, BAD_CAST "zz") == NULL);
    CHECK("cov_tree-5.4 xml prefix is predefined", xmlSearchNs(d, c2, BAD_CAST "xml") != NULL);
    xmlNsPtr *nsl = xmlGetNsList(d, c2);
    CHECK("cov_tree-5.5 namespace list", nsl && nsl[0] == ns && nsl[1] == NULL);
    xmlFree(nsl);
    /* move a node using a namespace into another document, then reconcile */
    xmlDocPtr d2 = xmlNewDoc(BAD_CAST "1.0");
    xmlNodePtr r2 = xmlNewDocNode(d2, NULL, BAD_CAST "other", NULL);
    xmlDocSetRootElement(d2, r2);
    xmlNodePtr moved = xmlDocCopyNode(c2, d2, 1);
    xmlAddChild(r2, moved);
    CHECK("cov_tree-5.6 copy keeps a valid ns", dump_is(d2, r2, "<other><a:c2 xmlns:a=\"urn:a\">x &amp; y</a:c2></other>"));
    xmlNodePtr adopt = xmlNewDocNode(d, ns, BAD_CAST "adopt", NULL);
    xmlAddChild(r, adopt);
    xmlUnlinkNode(adopt);
    xmlAddChild(r2, adopt);
    xmlSetTreeDoc(adopt, d2);
    CHECK("cov_tree-5.7 reconciliate", xmlReconciliateNs(d2, r2) >= 0);
    xmlChar *s2 = NULL; int l2 = 0;
    xmlDocDumpMemory(d2, &s2, &l2);
    CHECK("cov_tree-5.8 adopted node declares its ns", s2 && strstr((char *) s2, "urn:a") && strstr((char *) s2, ":adopt"));
    xmlFree(s2);
    xmlDOMWrapCtxtPtr wc = xmlDOMWrapNewCtxt();
    /* Revised in round 1: xmlCopyNode gives a copy without a document, so adopting it
     * "from d" was rejected (-1); xmlDocCopyNode keeps d as its document. */
    xmlNodePtr c1copy = xmlDocCopyNode(c2, d, 1);
    CHECK("cov_tree-5.9 DOM wrap adopt", xmlDOMWrapAdoptNode(wc, d, c1copy, d2, r2, 0) == 0);
    xmlAddChild(r2, c1copy);
    CHECK("cov_tree-5.10 DOM wrap reconcile", xmlDOMWrapReconcileNamespaces(wc, c1copy, 0) == 0);
    xmlDOMWrapFreeCtxt(wc);
    xmlFreeDoc(d2);

    /* 6. names */
    CHECK("cov_tree-6.1 valid NCName", xmlValidateNCName(BAD_CAST "a-b.c", 0) == 0);
    CHECK("cov_tree-6.2 colon not in NCName", xmlValidateNCName(BAD_CAST "a:b", 0) != 0);
    CHECK("cov_tree-6.3 QName", xmlValidateQName(BAD_CAST "a:b", 0) == 0 && xmlValidateQName(BAD_CAST "1a", 0) != 0);
    CHECK("cov_tree-6.4 Name", xmlValidateName(BAD_CAST "x:y:z", 0) == 0 && xmlValidateName(BAD_CAST "-x", 0) != 0);
    CHECK("cov_tree-6.5 NMTOKEN", xmlValidateNMToken(BAD_CAST "-x", 0) == 0 && xmlValidateNMToken(BAD_CAST "a b", 0) != 0);
    xmlChar *prefix = NULL;
    xmlChar *local = xmlSplitQName2(BAD_CAST "pre:loc", &prefix);
    CHECK("cov_tree-6.6 split QName", streq_free(local, "loc") && streq_free(prefix, "pre"));
    int plen = 0;
    const xmlChar *loc3 = xmlSplitQName3(BAD_CAST "pre:loc", &plen);
    CHECK("cov_tree-6.7 split QName3", loc3 && strcmp((char *) loc3, "loc") == 0 && plen == 3);
    xmlChar mem[20];
    xmlChar *q = xmlBuildQName(BAD_CAST "loc", BAD_CAST "pre", mem, sizeof(mem));
    CHECK("cov_tree-6.8 build QName", q && strcmp((char *) q, "pre:loc") == 0);
    if (q != mem) xmlFree(q);

    /* 7. copies */
    xmlDocPtr cp = xmlCopyDoc(d, 1);
    xmlChar *a = NULL, *bb = NULL; int la = 0, lb = 0;
    xmlDocDumpMemory(d, &a, &la);
    xmlDocDumpMemory(cp, &bb, &lb);
    CHECK("cov_tree-7.1 deep copy serializes identically", a && bb && strcmp((char *) a, (char *) bb) == 0);
    xmlFree(a); xmlFree(bb); xmlFreeDoc(cp);
    /* Revised in round 1: the first version added a document fragment with xmlAddChild
     * and then freed the fragment, expecting its children to be moved (DOM semantics).
     * xmlAddChild links the fragment node itself (tree.c, 2.15), so the free was a double
     * free (LLM error, crashed the test). Now a sibling list is added with xmlAddChildList. */
    xmlNodePtr f1 = xmlNewDocNode(d, NULL, BAD_CAST "f1", NULL);
    xmlAddNextSibling(f1, xmlNewDocNode(d, NULL, BAD_CAST "f2", NULL));
    xmlAddChildList(r, f1);
    CHECK("cov_tree-7.2 child list appended", xmlLastElementChild(r) &&
          strcmp((char *) xmlLastElementChild(r)->name, "f2") == 0 && f1->parent == r);
    xmlNodePtr frag = xmlNewDocFragment(d);
    CHECK("cov_tree-7.4 fragment node type", frag && frag->type == XML_DOCUMENT_FRAG_NODE);
    xmlFreeNode(frag);
    xmlNodePtr pc = (xmlNodePtr) xmlCopyProp(c1, xmlNewProp(c0, BAD_CAST "z", BAD_CAST "9"));
    CHECK("cov_tree-7.3 copy prop", pc && streq_free(xmlNodeGetContent((xmlNodePtr) pc), "9"));
    xmlFreeProp((xmlAttrPtr) pc);
    xmlFreeDoc(d);

    /* 8. parsed documents: line numbers, entity references */
    static const char src[] = "<!DOCTYPE r [<!ENTITY e 'ent-text'>]>\n<r>\n  <a/>\n  <b>&e;</b>\n</r>";
    xmlDocPtr pd = xmlReadMemory(src, sizeof(src) - 1, "p.xml", NULL, 0);
    xmlNodePtr pr = xmlDocGetRootElement(pd);
    xmlNodePtr pb = xmlLastElementChild(pr);
    CHECK("cov_tree-8.1 line numbers", xmlGetLineNo(xmlFirstElementChild(pr)) == 3 && xmlGetLineNo(pb) == 4);
    CHECK("cov_tree-8.2 entity ref kept without NOENT", pb->children && pb->children->type == XML_ENTITY_REF_NODE);
    CHECK("cov_tree-8.3 content expands entity", streq_free(xmlNodeGetContent(pb), "ent-text"));
    CHECK("cov_tree-8.4 list string keeps reference", streq_free(xmlNodeListGetString(pd, pb->children, 0), "&e;"));
    CHECK("cov_tree-8.6 list string in line expands", streq_free(xmlNodeListGetString(pd, pb->children, 1), "ent-text"));
    xmlBufferPtr buf = xmlBufferCreate();
    CHECK("cov_tree-8.5 buffer content", xmlNodeBufGetContent(buf, pb) == 0 && strcmp((char *) xmlBufferContent(buf), "ent-text") == 0);
    xmlBufferFree(buf);
    xmlFreeDoc(pd);
    GEN_DONE("gen_cov_tree");
}
