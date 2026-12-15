/* Round 4, coverage-directed: tree.c DOM-wrapper API and node paths.
 *
 * Gap: tree.c xmlDOMWrapCloneNode (220 uncovered), xmlDOMWrapRemoveNode (63),
 * xmlDOMWrapReconcileNamespaces (55), xmlDOMWrapNSNormAcquireNormalizedNs (45),
 * xmlDOMWrapAdoptBranch (41), xmlSearchNsByNamespaceStrict (45), xmlGetNodePath (55).
 * The DOM-wrapper functions move or copy nodes between documents while keeping
 * namespaces correct, as a DOM implementation on top of libxml2 needs.
 *
 * Oracle: tree.h doc comments for xmlDOMWrap* ("References of out-of scope
 * ns-decls are remapped to point to @destDoc ... ns-decls are created if needed"),
 * Namespaces in XML (a node's expanded name must not change when it is moved),
 * xmlGetNodePath ("Build a structure based Path for the given node").
 */
#include "gen_common.h"

/* expanded name of node: "{uri}local" */
static void ename(xmlNodePtr n, char *buf, size_t sz) {
    snprintf(buf, sz, "{%s}%s", n->ns ? (const char *) n->ns->href : "", (const char *) n->name);
}

/* every element and attribute in the subtree has a namespace that is declared in scope */
static int ns_ok(xmlDocPtr doc, xmlNodePtr n) {
    for (; n; n = n->next) {
        if (n->type != XML_ELEMENT_NODE) continue;
        if (n->ns) {
            xmlNsPtr f = xmlSearchNs(doc, n, n->ns->prefix);
            if (!f || !xmlStrEqual(f->href, n->ns->href)) return 0;
        }
        for (xmlAttrPtr a = n->properties; a; a = a->next)
            if (a->ns && !xmlStrEqual(a->ns->prefix, BAD_CAST "xml")) {
                xmlNsPtr f = xmlSearchNs(doc, n, a->ns->prefix);
                if (!f || !xmlStrEqual(f->href, a->ns->href)) return 0;
            }
        if (!ns_ok(doc, n->children)) return 0;
    }
    return 1;
}

static const char *SRC =
    "<s:root xmlns:s='urn:src' xmlns:a='urn:a' xmlns='urn:default'>"
    " <s:item a:attr='1' plain='p' xml:lang='en'>"
    "  <a:child><inner xmlns:b='urn:b' b:x='2'>text<![CDATA[cd]]><!--c--><?pi d?>&amp;</inner></a:child>"
    "  <nodefault xmlns=''/>"
    " </s:item>"
    " <s:other xmlns:a='urn:a2'><a:shadow a:y='3'/></s:other>"
    "</s:root>";

static const char *DST = "<d:dst xmlns:d='urn:dst' xmlns:a='urn:clash'><d:slot/></d:dst>";

int main(void) {
    gen_quiet();
    xmlDocPtr src = xmlReadMemory(SRC, (int) strlen(SRC), "src.xml", NULL, 0);
    xmlDocPtr dst = xmlReadMemory(DST, (int) strlen(DST), "dst.xml", NULL, 0);
    CHECK("dom-0.0 fixtures parsed", src && dst);
    if (!src || !dst) GEN_DONE("gen_cov4_dom");
    xmlNodePtr sroot = xmlDocGetRootElement(src), droot = xmlDocGetRootElement(dst);
    xmlNodePtr item = sroot->children;
    while (item && item->type != XML_ELEMENT_NODE) item = item->next;
    xmlNodePtr other = item->next;
    while (other && other->type != XML_ELEMENT_NODE) other = other->next;
    xmlNodePtr slot = droot->children;
    char before[128], after[128];

    /* 1.x deep clone into another document (xmlDOMWrapCloneNode) */
    xmlDOMWrapCtxtPtr w = xmlDOMWrapNewCtxt();
    xmlNodePtr clone = NULL;
    int r = xmlDOMWrapCloneNode(w, src, item, &clone, dst, slot, 1, 0);
    CHECK("dom-1.0 xmlDOMWrapCloneNode deep clone succeeds", r == 0 && clone != NULL);
    if (clone) {
        xmlAddChild(slot, clone);
        ename(item, before, sizeof before); ename(clone, after, sizeof after);
        CHECK("dom-1.1 clone keeps the expanded name", !strcmp(before, after));
        CHECK("dom-1.2 clone belongs to the destination document", clone->doc == dst);
        CHECK("dom-1.3 all namespaces of the clone are declared in scope", ns_ok(dst, droot));
        xmlChar *v = xmlGetNsProp(clone, BAD_CAST "attr", BAD_CAST "urn:a");
        CHECK("dom-1.4 namespaced attribute keeps its namespace (not urn:clash)", v && xmlStrEqual(v, BAD_CAST "1"));
        xmlFree(v);
        xmlChar *txt = xmlNodeGetContent(clone);
        CHECK("dom-1.5 deep clone copies text, CDATA and entity text", txt && strstr((char *) txt, "textcd&"));
        xmlFree(txt);
    }
    /* shallow clone and attribute clone */
    xmlNodePtr shallow = NULL;
    r = xmlDOMWrapCloneNode(w, src, item, &shallow, dst, droot, 0, 0);
    CHECK("dom-1.6 shallow clone has attributes but no children",
          r == 0 && shallow && shallow->children == NULL && shallow->properties != NULL);
    if (shallow) { xmlAddChild(droot, shallow); }
    xmlNodePtr aclone = NULL;
    r = xmlDOMWrapCloneNode(w, src, (xmlNodePtr) item->properties, &aclone, dst, droot, 1, 0);
    /* tree.h: returns 1 "if a node of unsupported (or not yet supported) type was given";
     * in 2.15 only element subtrees are supported as the starting node. */
    CHECK("dom-1.7 attribute as starting node: 'not supported' (1)", r == 1 && aclone == NULL);
    if (aclone) xmlFreeProp((xmlAttrPtr) aclone);
    /* clone of every child kind one by one */
    int kinds = 0, okc = 0;
    xmlNodePtr inner = item->children;
    while (inner && inner->type != XML_ELEMENT_NODE) inner = inner->next;
    inner = inner ? inner->children : NULL;           /* <inner> */
    for (xmlNodePtr k = inner ? inner->children : NULL; k; k = k->next) {
        xmlNodePtr c = NULL;
        kinds++;
        if (xmlDOMWrapCloneNode(w, src, k, &c, dst, droot, 1, 0) == 1 && c == NULL) okc++;
        xmlFreeNode(c);
    }
    CHECK("dom-1.8 text, CDATA, comment and PI as starting node: 'not supported' (1)", kinds >= 4 && okc == kinds);

    /* 2.x adopt (move) a subtree with xmlDOMWrapAdoptNode */
    xmlNodePtr moved = other;
    ename(moved->children, before, sizeof before);
    xmlUnlinkNode(moved);
    r = xmlDOMWrapAdoptNode(w, src, moved, dst, droot, 0);
    CHECK("dom-2.0 xmlDOMWrapAdoptNode succeeds", r == 0);
    xmlAddChild(droot, moved);
    ename(moved->children, after, sizeof after);
    CHECK("dom-2.1 adopted node keeps the expanded name of its child", !strcmp(before, after));
    CHECK("dom-2.2 adopted subtree belongs to the destination document", moved->doc == dst && moved->children->doc == dst);
    CHECK("dom-2.3 all namespaces still declared in scope after adoption", ns_ok(dst, droot));
    /* adopting an attribute */
    xmlAttrPtr plain = xmlHasProp(item, BAD_CAST "plain");
    xmlUnlinkNode((xmlNodePtr) plain);
    r = xmlDOMWrapAdoptNode(w, src, (xmlNodePtr) plain, dst, droot, 0);
    CHECK("dom-2.4 attribute adopted", r == 0 && plain->doc == dst);
    xmlFreeProp(plain);

    /* 3.x remove a node from its document, keeping its namespaces usable */
    xmlNodePtr child = item->children;
    while (child && child->type != XML_ELEMENT_NODE) child = child->next;    /* a:child */
    xmlNodePtr child2 = child->next;
    while (child2 && child2->type != XML_ELEMENT_NODE) child2 = child2->next;   /* nodefault */
    r = xmlDOMWrapRemoveNode(NULL, src, child, 0);
    CHECK("dom-3.0 xmlDOMWrapRemoveNode without a context succeeds", r == 0 && child->parent == NULL);
    CHECK("dom-3.1 ... and the removed node keeps its namespace (stored in doc->oldNs)",
          child->ns && xmlStrEqual(child->ns->href, BAD_CAST "urn:a"));
    xmlNodePtr inner2 = child->children;
    CHECK("dom-3.2 ... and so does its descendant with a namespace from an ancestor",
          inner2 && inner2->ns && xmlStrEqual(inner2->ns->href, BAD_CAST "urn:default"));
    xmlFreeNode(child);
    /* The same with a DOM-wrapper context: tree.h documents the same behaviour
     * ("substitute ns-references ... ensuring the removed branch to be autark"),
     * but the context branch is empty ("User defined.") and sets node->ns = NULL,
     * so the element silently leaves its namespace (finding 9). */
    xmlNodePtr s2 = xmlNewChild(item, NULL, BAD_CAST "s2", NULL);
    s2->ns = sroot->ns;                                   /* s:s2, s declared on the root */
    r = xmlDOMWrapRemoveNode(w, src, s2, 0);
    CHECK("dom-3.3 with a context, removed s:s2 keeps namespace urn:src",
          r == 0 && s2->ns && xmlStrEqual(s2->ns->href, BAD_CAST "urn:src"));
    xmlFreeNode(s2);
    (void) child2;

    /* 4.x reconcile namespaces after manual tree surgery */
    xmlNodePtr loose = xmlNewDocNode(dst, NULL, BAD_CAST "loose", NULL);
    xmlNsPtr foreign = xmlNewNs(NULL, BAD_CAST "urn:foreign", BAD_CAST "f");
    loose->ns = foreign;                            /* namespace declared nowhere in the tree */
    xmlSetNsProp(loose, foreign, BAD_CAST "fa", BAD_CAST "v");
    xmlNodePtr deep = xmlNewChild(loose, NULL, BAD_CAST "deep", NULL);
    deep->ns = foreign;
    xmlAddChild(droot, loose);
    r = xmlDOMWrapReconcileNamespaces(w, loose, 0);
    CHECK("dom-4.0 xmlDOMWrapReconcileNamespaces succeeds", r == 0);
    CHECK("dom-4.1 after reconciliation every namespace is declared in scope", ns_ok(dst, droot));
    xmlFreeNs(foreign);
    r = xmlReconciliateNs(dst, droot);
    CHECK("dom-4.2 xmlReconciliateNs on the whole tree", r >= 0 && ns_ok(dst, droot));

    /* 5.x namespace search helpers */
    xmlNsPtr found = xmlSearchNsByHref(src, item, BAD_CAST "urn:a");
    CHECK("dom-5.0 xmlSearchNsByHref finds prefix a", found && xmlStrEqual(found->prefix, BAD_CAST "a"));
    found = xmlSearchNsByHref(src, item, BAD_CAST "http://www.w3.org/XML/1998/namespace");
    CHECK("dom-5.1 the xml namespace is always found", found && xmlStrEqual(found->prefix, BAD_CAST "xml"));
    xmlNsPtr *list = xmlGetNsList(src, item);
    int nl = 0;
    while (list && list[nl]) nl++;
    CHECK("dom-5.2 xmlGetNsList lists the 3 namespaces in scope", nl == 3);
    xmlFree(list);

    /* 6.x xmlGetNodePath for every kind of node */
    const char *ptxt = "<r xmlns:n='urn:n'><a/><a x='1'><n:b/><n:b/>t<!--c--><?p?><![CDATA[x]]></a><c/></r>";
    xmlDocPtr p = xmlReadMemory(ptxt, (int) strlen(ptxt), "p.xml", NULL, 0);
    int paths = 0;
    if (p) {
        xmlNodePtr a2 = xmlDocGetRootElement(p)->children->next;
        xmlChar *path = xmlGetNodePath(a2);
        CHECK("dom-6.0 path of the second <a> is /r/a[2]", path && !strcmp((char *) path, "/r/a[2]"));
        xmlFree(path);
        path = xmlGetNodePath((xmlNodePtr) a2->properties);
        CHECK("dom-6.1 path of attribute x is /r/a[2]/@x", path && !strcmp((char *) path, "/r/a[2]/@x"));
        xmlFree(path);
        for (xmlNodePtr k = a2->children; k; k = k->next) {
            path = xmlGetNodePath(k);
            if (path) paths++;
            if (k->type == XML_TEXT_NODE)
                /* XPath: CDATA is a text node too, so the text node is the first of two */
                CHECK("dom-6.2 path of the text node is /r/a[2]/text()[1]", path && !strcmp((char *) path, "/r/a[2]/text()[1]"));
            if (k == a2->children)
                CHECK("dom-6.3 path of the first n:b uses its prefix and position", path && !strcmp((char *) path, "/r/a[2]/n:b[1]"));
            xmlFree(path);
        }
        path = xmlGetNodePath((xmlNodePtr) p);
        CHECK("dom-6.4 path of the document is /", path && !strcmp((char *) path, "/"));
        xmlFree(path);
        xmlFreeDoc(p);
    }
    CHECK("dom-6.5 every child of <a> has a path", paths == 6);

    /* 7.x copy whole documents and DTDs, compare */
    xmlDocPtr cp = xmlCopyDoc(dst, 1);
    CHECK("dom-7.0 xmlCopyDoc recursive", cp && ns_ok(cp, xmlDocGetRootElement(cp)));
    xmlFreeDoc(cp);
    const char *dtxt = "<!DOCTYPE r [<!ELEMENT r ANY><!ENTITY e 'x'><!ATTLIST r a CDATA 'd'>]><r>&e;</r>";
    xmlDocPtr dtdd = xmlReadMemory(dtxt, (int) strlen(dtxt), "t.xml", NULL, 0);
    if (dtdd) {
        xmlDtdPtr dc = xmlCopyDtd(dtdd->intSubset);
        CHECK("dom-7.1 xmlCopyDtd copies declarations", dc && dc->children != NULL);
        xmlFreeDtd(dc);
        cp = xmlCopyDoc(dtdd, 1);
        CHECK("dom-7.2 xmlCopyDoc copies the internal subset and entity references",
              cp && cp->intSubset && xmlDocGetRootElement(cp)->children &&
              xmlDocGetRootElement(cp)->children->type == XML_ENTITY_REF_NODE);
        xmlFreeDoc(cp);
        xmlFreeDoc(dtdd);
    }
    xmlDOMWrapFreeCtxt(w);
    xmlFreeDoc(src);
    xmlFreeDoc(dst);
    GEN_DONE("gen_cov4_dom");
}
