/**
 * @file XmlParserTest.cpp
 * @brief test (not part of the game)
 * @details
 *   The XML reader against the original parser (`S4REBUILD_XMLTEST=1`, at the start of the game, see TestSwitches.cpp): compiled
 *   only by `build.cmd test`. The original is called by its address, so the rebuilt hooks run when installed and the originals
 *   when they are left out with S4REBUILD_SKIP (full kHooks names, comma separated).
 */

/*
 * XmlParserTest.cpp - test switch (not part of the original): S4REBUILD_XMLTEST=1 parses a few documents with the XML reader
 * (main/test, S4R_TESTS) and checks the trees:
 *  1. declaration, comment, a root with two attributes (both quote styles), two child elements with attributes (one with text,
 *     one self-closing), a CDATA section, CRLF line ends;
 *  2. a minimal document without declaration;
 *  3. entity references in text and attribute values: observed and logged only (not checked);
 *  4. two malformed documents: a parse error must be thrown (the code and the line are logged).
 * Every parsed tree is also logged as a canonical dump ("xml dump ..."), so a run with and without the XML hooks can be compared.
 *
 * Calls (all by the original's address; the reader is 0x1C bytes and starts with the vptr of CUnnamedVptrA):
 *   0x58A870 CUnnamedVptrA::Construct   (thiscall, no arguments; returns this)   the reader
 *   0x58AFD0 TextLineReader::Init       (thiscall, start and length; ret 8; eax = the document)
 *   0x58A890 CUnnamedVptrA::ScalarDeletingDtor (thiscall, flags; flag 1 frees the reader)
 *   document: vtable slot 0 (thiscall, flags 1 frees it); element and text nodes: slot 2 (value copy, hidden result), slot 3 (IsKind)
 *   0x5919B0 XmlElement::FindAttribute (thiscall, a C string; the sentinel 0xA32B30 when none)
 * A parse error is a C++ exception of the original (type AdvXMLParser::ParsingException, the object's code at +4, line +8,
 * column +0xC, see io::xml::XmlParseError); it is caught with CATCH_TYPE_TRY, as CHJBMgr.cpp does.
 *
 * Assumed, not verified by a run (see the report of the port): the attributes are found through
 * FindAttribute, their value read with slot 2); whitespace between the elements of case 1 is not used, so the child counts do
 * not depend on it; the document defaults (version "1.0", encoding "UTF-8") stay when there is no declaration; the CDATA child's
 * name is "#cdata-section".
 */
#ifdef S4R_TESTS

#include "s4.h"
#include "msvc6.h"
#include "msvc6_string.h"
#include "msvc6_heap.h"
#include "io/TextLineReader.hpp"
#include "io/xml/XmlDeclaration.hpp"
#include "io/xml/XmlElement.hpp"
#include "io/xml/XmlParseError.hpp"

using msvc6::CatchTypeFrame;

namespace {

typedef void *(CC_THISCALL *ReaderCtorFn)(void *self);                          /* 0x58A870 */
typedef void *(CC_THISCALL *ReaderDtorFn)(void *self, uint32_t flags);          /* 0x58A890 */
typedef uint32_t (CC_THISCALL *InitFn)(void *self, uint8_t *start, uint32_t len); /* 0x58AFD0; ret 8 */
typedef bool (CC_THISCALL *IsKindFn)(void *self, uint32_t kind);                /* vtable slot 3 */
typedef msvc6::MsvcString *(CC_THISCALL *ValueFn)(void *self, msvc6::MsvcString *out); /* vtable slots 1 and 2 */
typedef void *(CC_THISCALL *NodeDtorFn)(void *self, uint32_t flags);            /* vtable slot 0 */
typedef void *(CC_THISCALL *FindAttributeFn)(void *self, const char *name);         /* 0x5919B0; ret 4 */

const uint32_t kReaderCtor = 0x0058A870u;
const uint32_t kReaderDtor = 0x0058A890u;
const uint32_t kReaderInit = 0x0058AFD0u;
const uint32_t kFindAttribute = 0x005919B0u;
const uint32_t kNotFoundSentinel = 0x00A32B30u;
const uint32_t kDocRootOffset = 0x50u;           /* XmlDocument: the root element pointer (0x58B0A0 stores it) */
const uint32_t kReaderSize = 0x1Cu;
const uint32_t kNameOffset = 4u;                 /* MsvcString name of a node */

const uint32_t kKindElement = 1u;
const uint32_t kKindText = 3u;
const uint32_t kKindCData = 4u;
const uint32_t kKindPI = 7u;
const uint32_t kKindComment = 8u;
const uint32_t kKindDocument = 9u;

const char *kParsingException = ".?AVParsingException@AdvXMLParser@@";
const uint32_t kErrVersionMissing = 0x11u;
const uint32_t kErrTrailingText = 0x2Bu;

unsigned g_checks = 0;
unsigned g_failed = 0;

/* one parse: the document (null when it threw) and the error's fields */
struct Parsed {
    void *doc;
    bool threw;
    uint32_t code;
    uint32_t line;
    uint32_t column;
};

void **VTable(void *obj)
{
    return *(void ***)obj;
}

unsigned TextLength(const char *text)
{
    unsigned n = 0;
    while (text[n] != '\0')
        n++;
    return n;
}

bool SameText(const char *a, const char *b)
{
    unsigned i = 0;
    for (;; i++) {
        if (a[i] != b[i])
            return false;
        if (a[i] == '\0')
            return true;
    }
}

/* copies the text (cut to cap - 1) into buf */
void CopyText(char *buf, unsigned cap, const char *text)
{
    unsigned i = 0;
    for (; i + 1 < cap && text[i] != '\0'; i++)
        buf[i] = text[i];
    buf[i] = '\0';
}

void Verify(bool ok, const char *what, const char *got = nullptr, const char *want = nullptr)
{
    g_checks++;
    if (ok) {
        S4R_Log("xml test ok: %s", what);
        return;
    }
    g_failed++;
    if (got != nullptr && want != nullptr)
        S4R_Log("xml test FAIL: %s: got \"%s\", want \"%s\"", what, got, want);
    else
        S4R_Log("xml test FAIL: %s", what);
}

/* the node's kind by slot 3, probing the kinds the reader creates; 0 when none matches */
uint32_t KindOf(void *node)
{
    static const uint32_t kinds[] = { kKindElement, kKindText, kKindCData, kKindPI, kKindComment, kKindDocument };
    for (unsigned i = 0; i < sizeof kinds / sizeof kinds[0]; i++) {
        if (((IsKindFn)VTable(node)[3])(node, kinds[i]))
            return kinds[i];
    }
    return 0;
}

/* the node's name (the MsvcString at +4); "" when the node has no buffer */
const char *NameOf(void *node)
{
    const msvc6::MsvcString *name = (const msvc6::MsvcString *)((uint8_t *)node + kNameOffset);
    return name->CStr();
}

/* the value of a text, CDATA or comment node: copied into buf (slot 2 writes a new string into the hidden result) */
void ValueText(void *node, char *buf, unsigned cap)
{
    msvc6::MsvcString out;
    out.allocator = 0;
    out.ptr = nullptr;
    out.len = 0;
    out.res = 0;
    ((ValueFn)VTable(node)[2])(node, &out);
    CopyText(buf, cap, out.CStr());
    out.Free();
}

/* the attribute (found by name), or null */
void *FindAttribute(void *element, const char *name)
{
    void *found = ((FindAttributeFn)kFindAttribute)(element, name);
    if (found == nullptr || (uint32_t)(uintptr_t)found == kNotFoundSentinel)
        return nullptr;
    return found;
}

/* the value of an attribute into buf; false when the element has no such attribute */
bool AttributeText(void *element, const char *name, char *buf, unsigned cap)
{
    void *attr = FindAttribute(element, name);
    if (attr == nullptr) {
        buf[0] = '\0';
        return false;
    }
    ValueText(attr, buf, cap);
    return true;
}

/* the element's child nodes (the base vector): all of them when kind is 0, else those of that kind */
unsigned CountChildren(void *element, uint32_t kind)
{
    io::xml::XmlElement *el = (io::xml::XmlElement *)element;
    unsigned n = 0;
    for (void **slot = el->begin; slot < el->end; slot++) {
        if (kind == 0 || KindOf(*slot) == kind)
            n++;
    }
    return n;
}

void *NthChild(void *element, uint32_t kind, unsigned index)
{
    io::xml::XmlElement *el = (io::xml::XmlElement *)element;
    unsigned n = 0;
    for (void **slot = el->begin; slot < el->end; slot++) {
        if (KindOf(*slot) != kind)
            continue;
        if (n == index)
            return *slot;
        n++;
    }
    return nullptr;
}

/* the canonical dump: one line per node; an element's attributes first, then its child nodes, indented by depth */
void DumpNode(void *node, unsigned depth, const char *tag)
{
    const uint32_t kind = KindOf(node);
    char value[256];
    value[0] = '\0';
    if (kind == kKindText || kind == kKindCData || kind == kKindComment)
        ValueText(node, value, sizeof value);
    S4R_Log("xml dump %s d=%u kind=%u name=\"%s\" value=\"%s\"", tag, depth, kind, NameOf(node), value);
    if (kind == kKindElement) {
        io::xml::XmlElement *el = (io::xml::XmlElement *)node;
        for (void **slot = el->attributeBegin; slot < el->attributeEnd; slot++) {
            ValueText(*slot, value, sizeof value);
            S4R_Log("xml dump %s d=%u attribute name=\"%s\" value=\"%s\"", tag, depth + 1, NameOf(*slot), value);
        }
        for (void **slot = el->begin; slot < el->end; slot++)
            DumpNode(*slot, depth + 1, tag);
    }
}

void DumpDocument(void *doc, const char *tag)
{
    const io::xml::XmlDeclaration *decl = (const io::xml::XmlDeclaration *)doc;
    S4R_Log("xml dump %s decl version=\"%s\" encoding=\"%s\" standalone=%u", tag, decl->version.CStr(),
            decl->encoding.CStr(), (unsigned)decl->standalone);
    void *root = *(void **)((uint8_t *)doc + kDocRootOffset);
    if (root != nullptr)
        DumpNode(root, 0, tag);
    else
        S4R_Log("xml dump %s root none", tag);
}

void DeleteDocument(void *doc)
{
    ((NodeDtorFn)VTable(doc)[0])(doc, 1);
}

/* the parse, with the catch around the original's call: a noinline body, as the other catch sites of the code base
 * (the frame is set up with setjmp, so the locals it uses stay plain). */
__attribute__((noinline)) void ParseGuarded(const char *text, Parsed &r)
{
    r.doc = nullptr;
    r.threw = false;
    r.code = 0;
    r.line = 0;
    r.column = 0;

    const unsigned len = TextLength(text);
    uint8_t *buf = (uint8_t *)game_new(len + 1);
    for (unsigned i = 0; i < len; i++)
        buf[i] = (uint8_t)text[i];
    void *reader = ((ReaderCtorFn)kReaderCtor)(game_new(kReaderSize));

    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, kParsingException)) {
        r.doc = (void *)(uintptr_t)((InitFn)kReaderInit)(reader, buf, len);
        CatchType_End(frame);
    } else {
        const io::xml::XmlParseError *error = (const io::xml::XmlParseError *)(const void *)frame.thrown;
        r.threw = true;
        r.code = error->code;
        r.line = error->line;
        r.column = error->column;
    }
    ((ReaderDtorFn)kReaderDtor)(reader, 1);
    game_delete(buf);
}

/* case 1: the full document */
const char kDocFull[] =
    "<?xml version=\"1.0\" encoding='UTF-8' standalone=\"yes\"?>\r\n"
    "<!-- a comment -->\r\n"
    "<root a=\"1\" b='two'><item k=\"v\">text</item><empty x=\"y\"/><![CDATA[raw <data>]]></root>\r\n";

/* case 2: no declaration */
const char kDocMinimal[] = "<root/>";

/* case 3: entity references, observed only */
const char kDocEntities[] = "<root a=\"x&amp;y\">p&lt;q&gt;r &amp; s</root>";

/* case 4: malformed documents, the error code expected */
const char kDocNoVersion[] = "<?xml encoding=\"UTF-8\"?><root/>";
const char kDocTrailing[] = "<root/>x";

void CheckFullDocument()
{
    Parsed r;
    ParseGuarded(kDocFull, r);
    Verify(!r.threw && r.doc != nullptr, "full document parses");
    if (r.threw || r.doc == nullptr) {
        S4R_Log("xml test info: full document raised code 0x%X at line %u column %u", r.code, r.line, r.column);
        return;
    }
    DumpDocument(r.doc, "full");

    const io::xml::XmlDeclaration *decl = (const io::xml::XmlDeclaration *)r.doc;
    Verify(SameText(decl->version.CStr(), "1.0"), "full: version", decl->version.CStr(), "1.0");
    Verify(SameText(decl->encoding.CStr(), "UTF-8"), "full: encoding", decl->encoding.CStr(), "UTF-8");
    Verify(decl->standalone == 1, "full: standalone yes");

    void *root = *(void **)((uint8_t *)r.doc + kDocRootOffset);
    Verify(root != nullptr && KindOf(root) == kKindElement, "full: root is an element");
    if (root != nullptr) {
        Verify(SameText(NameOf(root), "root"), "full: root name", NameOf(root), "root");

        char text[256];
        AttributeText(root, "a", text, sizeof text);
        Verify(SameText(text, "1"), "full: root attribute a (double quotes)", text, "1");
        AttributeText(root, "b", text, sizeof text);
        Verify(SameText(text, "two"), "full: root attribute b (single quotes)", text, "two");

        Verify(CountChildren(root, kKindElement) == 2, "full: root has two element children");
        Verify(CountChildren(root, kKindCData) == 1, "full: root has one CDATA section");

        void *item = NthChild(root, kKindElement, 0);
        void *empty = NthChild(root, kKindElement, 1);
        Verify(item != nullptr && SameText(NameOf(item), "item"), "full: first child is item", item ? NameOf(item) : "",
               "item");
        Verify(empty != nullptr && SameText(NameOf(empty), "empty"), "full: second child is empty",
               empty ? NameOf(empty) : "", "empty");

        if (item != nullptr) {
            AttributeText(item, "k", text, sizeof text);
            Verify(SameText(text, "v"), "full: item attribute k", text, "v");
            Verify(CountChildren(item, kKindText) == 1, "full: item has one text child");
            void *textNode = NthChild(item, kKindText, 0);
            if (textNode != nullptr) {
                ValueText(textNode, text, sizeof text);
                Verify(SameText(text, "text"), "full: item text value", text, "text");
            }
        }
        if (empty != nullptr) {
            AttributeText(empty, "x", text, sizeof text);
            Verify(SameText(text, "y"), "full: empty attribute x", text, "y");
            Verify(CountChildren(empty, kKindText) == 0, "full: empty has no text child");
        }

        void *cdata = NthChild(root, kKindCData, 0);
        if (cdata != nullptr) {
            ValueText(cdata, text, sizeof text);
            Verify(SameText(text, "raw <data>"), "full: CDATA value", text, "raw <data>");
            Verify(SameText(NameOf(cdata), "#cdata-section"), "full: CDATA name", NameOf(cdata), "#cdata-section");
        }
    }
    DeleteDocument(r.doc);
}

void CheckMinimalDocument()
{
    Parsed r;
    ParseGuarded(kDocMinimal, r);
    Verify(!r.threw && r.doc != nullptr, "minimal document parses");
    if (r.threw || r.doc == nullptr) {
        S4R_Log("xml test info: minimal document raised code 0x%X at line %u column %u", r.code, r.line, r.column);
        return;
    }
    DumpDocument(r.doc, "minimal");

    const io::xml::XmlDeclaration *decl = (const io::xml::XmlDeclaration *)r.doc;
    Verify(SameText(decl->version.CStr(), "1.0"), "minimal: default version", decl->version.CStr(), "1.0");
    Verify(SameText(decl->encoding.CStr(), "UTF-8"), "minimal: default encoding", decl->encoding.CStr(), "UTF-8");

    void *root = *(void **)((uint8_t *)r.doc + kDocRootOffset);
    Verify(root != nullptr && SameText(NameOf(root), "root"), "minimal: root name", root ? NameOf(root) : "", "root");
    Verify(root != nullptr && CountChildren(root, 0) == 0, "minimal: root has no children");
    DeleteDocument(r.doc);
}

void CheckEntities()
{
    Parsed r;
    ParseGuarded(kDocEntities, r);
    if (r.threw || r.doc == nullptr) {
        S4R_Log("xml test info: entity document raised code 0x%X at line %u column %u (not checked)", r.code, r.line,
                r.column);
        return;
    }
    DumpDocument(r.doc, "entities");
    void *root = *(void **)((uint8_t *)r.doc + kDocRootOffset);
    char attr[256];
    char text[256];
    attr[0] = '\0';
    text[0] = '\0';
    if (root != nullptr) {
        AttributeText(root, "a", attr, sizeof attr);
        if (CountChildren(root, kKindText) > 0)
            ValueText(NthChild(root, kKindText, 0), text, sizeof text);
    }
    S4R_Log("xml test info: entities attribute a=\"%s\" text=\"%s\" (observed, not checked)", attr, text);
    DeleteDocument(r.doc);
}

void CheckMalformed(const char *what, const char *text, uint32_t wantCode)
{
    Parsed r;
    ParseGuarded(text, r);
    if (!r.threw) {
        Verify(false, what);
        if (r.doc != nullptr)
            DeleteDocument(r.doc);
        return;
    }
    S4R_Log("xml test info: %s raised code 0x%X at line %u column %u", what, r.code, r.line, r.column);
    Verify(r.code == wantCode, what);
}

} /* namespace */

void S4R_XmlParserSelfTest()
{
    g_checks = 0;
    g_failed = 0;
    CheckFullDocument();
    CheckMinimalDocument();
    CheckEntities();
    CheckMalformed("malformed: version missing raises 0x11", kDocNoVersion, kErrVersionMissing);
    CheckMalformed("malformed: text after the root raises 0x2B", kDocTrailing, kErrTrailingText);
    S4R_Log("xml test: %u checks, %u failed", g_checks, g_failed);
}

#endif /* S4R_TESTS */
