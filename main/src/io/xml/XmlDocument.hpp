/* io/xml/XmlDocument.hpp - the document object of the XML reader (namespace io::xml; GUESS from the DOM node type 9,
 * DOCUMENT_NODE, and from the name "#document" its constructor gives it).
 *
 * Primary base: game::COwnedObjectList. The constructor 0x593850 calls the list constructor 0x58F6E0 first, and the destructor
 * body 0x593A40 calls the list destructor body 0x58F740 last, so the document is a named list of owned elements (the listing
 * is authoritative; the base is not XmlNode). The factory 0x593FD0 allocates 0x58 bytes, which is sizeof(XmlDocument).
 *
 * Layout, from 0x593850 (constructor) and 0x593A40 (destructor body):
 *   +0x00..+0x2B: game::COwnedObjectList
 *   +0x2C: version, a std::string ("1.0"); the XmlDeclaration functions read it at the same offset
 *   +0x3C: encoding, a std::string ("UTF-8"); XmlDeclaration reads it at the same offset
 *   +0x4C: standalone, one byte (1)
 *   +0x50: one dword (0); no reader found yet
 *   +0x54: a pointer to the object itself (0x58B590 stores its argument at this; a guess)
 *
 * Ported here:
 *   0x593850 ConstructDocument (thiscall, no arguments; ret 0; returns this)
 *   0x593A40 DestroyDocumentBody (thiscall, no arguments; ret 0)
 *   0x593FB0 IsKind (slot 3 of vtable 0x604DF4; thiscall, one stack argument: the kind; ret 4): kind == 9 (DOCUMENT_NODE).
 *            The original's other path calls 0x58F100, which only returns false.
 * Not ported: the scalar deleting destructor 0x593A20 (XmlNodeScalarDtor593A20, which calls the body 0x593A40 by address),
 * and the other slots of the vtable 0x604DF4 (XmlDeclaration::Write is slot 5).
 * The constructor's exception frame (handler 0x5BFE09, FuncInfo 0x61D8E8) is reproduced with msvc6::UnwindGuard: the name temporary,
 * the list body, the version and the encoding are released in the order of the original's unwind states (see XmlDocument.cpp).
 */
#ifndef S4R_IO_XML_XMLDOCUMENT_HPP
#define S4R_IO_XML_XMLDOCUMENT_HPP

#include "msvc6.h"
#include "msvc6_string.h"
#include "game/COwnedObjectList.hpp"

namespace io {
namespace xml {

class XmlDocument : public game::COwnedObjectList {
public:
    /* 0x593850 (thiscall, no arguments; ret 0; returns this): the constructor. The list is built with the name "#document" and
     * the default owner list; then the version "1.0", the encoding "UTF-8", standalone 1, the dword at +0x50 (0), the self
     * pointer at +0x54, and the vtable 0x604DF4 last. */
    XmlDocument *ConstructDocument();

    /* 0x593A40 (thiscall, no arguments; ret 0): the destructor body. Releases the encoding, then the version, then the base body
     * (the list destructor body 0x58F740). The vtable is not written here. */
    void DestroyDocumentBody();

    /* 0x593FB0 (slot 3; thiscall, one stack argument: the kind; ret 4): kind == 9 */
    static bool IsKind(uint32_t kind);

    msvc6::MsvcString version;  /* +0x2C */
    msvc6::MsvcString encoding; /* +0x3C */
    uint8_t standalone;         /* +0x4C: 1 after construction */
    uint8_t padding4D[3];       /* +0x4D */
    uint32_t reserved50;        /* +0x50: zeroed by the constructor */
    XmlDocument *selfPointer;   /* +0x54: this, after construction (guess: a back pointer) */
};

static_assert(offsetof(XmlDocument, version) == 0x2C, "version");
static_assert(offsetof(XmlDocument, encoding) == 0x3C, "encoding");
static_assert(offsetof(XmlDocument, standalone) == 0x4C, "standalone");
static_assert(offsetof(XmlDocument, reserved50) == 0x50, "reserved50");
static_assert(offsetof(XmlDocument, selfPointer) == 0x54, "selfPointer");
static_assert(sizeof(XmlDocument) == 0x58, "the factory allocates 0x58 bytes");

/* thunks: the original calling conventions (this in ecx; no stack arguments; the constructor returns this in eax) */
XmlDocument *CC_THISCALL S4R_XmlDocument_ConstructDocument(XmlDocument *self); /* 0x593850; ret 0; returns this */
void CC_THISCALL S4R_XmlDocument_DestroyDocumentBody(XmlDocument *self);       /* 0x593A40; ret 0 */
bool CC_THISCALL S4R_XmlDocument_IsKind(XmlDocument *self, uint32_t kind);     /* 0x593FB0; ret 4 */

} // namespace xml
} // namespace io

#endif
