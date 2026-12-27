/* io/xml/XmlElement.hpp - the element node of the XML reader (namespace io::xml; GUESS from the DOM node type 1, ELEMENT_NODE).
 *
 * Derived from game::COwnedObjectList (the base constructor 0x58F6E0 and destructor 0x58F740 of this class are the
 * COwnedObjectList ones; the vtable 0x604D94 is written over the base's 0x604D18 by the constructors). It is NOT derived
 * from XmlNode: the layout below does not fit XmlNode (0x18 bytes, the name at +4).
 *
 * Layout (from the constructors 0x591520 and 0x591580 and the destructor 0x5915C0):
 *   +0x00 vtable (0x604D94), +0x04 .. +0x2B base (COwnedObjectList; the base flag at +0x18, the base vector at +0x1C..+0x24)
 *   +0x2C flag byte (the low byte of the source argument of the constructor)
 *   +0x30 attributeBegin, +0x34 attributeEnd, +0x38 attributeCapEnd: the attribute pointers (vector of object pointers). The child
 *        nodes (elements, text, CDATA, comments) are in the base vector at +0x1C
 *   +0x3C flag byte (zeroed by the constructors)
 *
 * Ported here:
 *   0x591900 IsKind (slot 3 of vtable 0x604D94; thiscall, one stack argument: the kind; ret 4): kind == 1 (ELEMENT_NODE).
 *            The original's other path calls 0x58F100, which only returns false.
 *   0x591520 ConstructDefault (thiscall, one stack argument: the source; ret 4; returns this): owner = the global default
 *            owner list (0xA32A60), then the same as the next constructor.
 *   0x591580 Construct (thiscall, two stack arguments: the owner, the source; ret 8; returns this): the base constructor
 *            0x58F6E0 (original, called by its address), flag +0x2C = low byte of the source, attributes and flag +0x3C zeroed.
 *   0x5915C0 DestroyChildren (thiscall, no arguments; ret 0): the destructor body. Each attribute is deleted through its
 *            slot 0 (flag 1), the attribute buffer is released, then the base destructor 0x58F740 (original) runs.
 *   0x5919B0 FindAttribute (thiscall, one stack argument: a C string; ret 4): the first attribute whose name (MsvcString at
 *            attribute +4) equals the string; returns the attribute, or the sentinel 0xA32B30 (a global of the original) when none.
 *   0x591920 CreateChildElement (the body of slot 4, reached through the original thunk 0x5919A0; thiscall, one stack argument:
 *            the owner; ret 4; returns the child or null). The name of the slot's role is a guess.
 */
#ifndef S4R_IO_XML_XMLELEMENT_HPP
#define S4R_IO_XML_XMLELEMENT_HPP

#include "msvc6.h"
#include "msvc6_string.h"
#include "game/COwnedObjectList.hpp"
#include "io/xml/XmlTextWriter.hpp"

namespace io {
namespace xml {

class XmlElement : public game::COwnedObjectList {
public:
    /* 0x5A1FF0 (vtable 0x604D94 slot 5; thiscall, one stack argument: the XML text writer; ret 4): writes "<name", each attribute
     * after a space (slot 5 of each), then "/>" when there are no children, else ">", the children, "</name>". Enters a level of
     * the writer first; the level is left with LeaveLevel (children) or MarkLevelLeft (no children). */
    void Write(XmlTextWriter *writer);

    /* 0x591900 (slot 3; thiscall, one stack argument: the kind; ret 4): kind == 1 */
    static bool IsKind(uint32_t kind);

    /* 0x591520 (thiscall, one stack argument: the source; ret 4; returns this): the owner is the default owner list */
    XmlElement *ConstructDefault(const msvc6::MsvcString *source);

    /* 0x591580 (thiscall, two stack arguments: the owner, the source; ret 8; returns this) */
    XmlElement *Construct(game::COwnedObjectList *owner, const msvc6::MsvcString *source);

    /* 0x591560 (thiscall, one stack argument: the flags; ret 4; returns this): the destructor body DestroyChildren, then
     * operator delete when bit 0 of the flags is set */
    XmlElement *ScalarDeletingDtor(uint32_t flags);

    /* 0x5915C0 (thiscall, no arguments; ret 0): the destructor body (the base destructor is called last) */
    void DestroyChildren();

    /* 0x5919B0 (thiscall, one stack argument: the name; ret 4): the attribute with that name among the attributes, or the sentinel 0xA32B30 */
    void *FindAttribute(const char *name);

    /* 0x591920 (thiscall, one stack argument: the owner; ret 4; returns the child in eax, or null) */
    XmlElement *CreateChildElement(game::COwnedObjectList *owner);

    /* The three functions below concatenate the text of every child (virtual slot 2 of each child, which fills a scratch string
     * and returns the text) and return it through the one stack argument (the result, ret 4; returns the result in eax).
     * The text is trimmed as the function says. The names of their roles are guesses.
     * Owner check (vtable slot 2 of each class; the bodies are the same code on the same COwnedObjectList base):
     *   0x5904F0 is slot 2 of vtable 0x604D30 (AttDefaultList), 0x593E00 is slot 2 of vtable 0x604DF4 (XmlDocument), and only
     *   0x591730 is slot 2 of vtable 0x604D94 (XmlElement). The two members for 0x5904F0 and 0x593E00 keep the XmlElement names
     *   because dllmain.cpp binds those hook names; moving them to AttDefaultList and XmlDocument needs that edit. */

    /* 0x5904F0 (slot 2 of AttDefaultList, see above): the concatenation, then the trailing whitespace is trimmed (0x58ED20) */
    msvc6::MsvcString *GatherChildTextTrimRight(msvc6::MsvcString *result);

    /* 0x593E00 (slot 2 of XmlDocument, see above): the concatenation, then both ends are trimmed (TrimXmlWhitespace) */
    msvc6::MsvcString *GatherChildTextTrimmed(msvc6::MsvcString *result);

    /* 0x591730 (slot 2 of XmlElement): the concatenation, then both ends are trimmed unless flag3C is set */
    msvc6::MsvcString *GatherChildTextTrimmedUnlessFlag(msvc6::MsvcString *result);

    uint8_t flag2C;                 /* +0x2C: the low byte of the constructor's source argument */
    void **attributeBegin;              /* +0x30 */
    void **attributeEnd;                /* +0x34 */
    void **attributeCapEnd;             /* +0x38 */
    uint8_t flag3C;                 /* +0x3C: zeroed by the constructors */
};

static_assert(offsetof(XmlElement, flag2C) == 0x2C, "flag2C");
static_assert(offsetof(XmlElement, attributeBegin) == 0x30, "attributeBegin");
static_assert(offsetof(XmlElement, attributeEnd) == 0x34, "attributeEnd");
static_assert(offsetof(XmlElement, attributeCapEnd) == 0x38, "attributeCapEnd");
static_assert(offsetof(XmlElement, flag3C) == 0x3C, "flag3C");

/* thunks: the original calling conventions (this in ecx, the stack arguments as the original; the callee pops them) */
bool CC_THISCALL S4R_XmlElement_IsKind(XmlElement *self, uint32_t kind); /* 0x591900; ret 4 */
XmlElement *CC_THISCALL S4R_XmlElement_ConstructDefault(XmlElement *self, const msvc6::MsvcString *source); /* 0x591520; ret 4 */
XmlElement *CC_THISCALL S4R_XmlElement_Construct(XmlElement *self, game::COwnedObjectList *owner,
                                                 const msvc6::MsvcString *source);                           /* 0x591580; ret 8 */
XmlElement *CC_THISCALL S4R_XmlElement_ScalarDeletingDtor(XmlElement *self, uint32_t flags); /* 0x591560; ret 4 */
void CC_THISCALL S4R_XmlElement_DestroyChildren(XmlElement *self);                                           /* 0x5915C0; ret 0 */
void *CC_THISCALL S4R_XmlElement_FindAttribute(XmlElement *self, const char *name);                         /* 0x5919B0; ret 4 */
XmlElement *CC_THISCALL S4R_XmlElement_CreateChildElement(XmlElement *self, game::COwnedObjectList *owner); /* 0x591920; ret 4 */
void CC_THISCALL S4R_XmlElement_Write(XmlElement *self, XmlTextWriter *writer); /* 0x5A1FF0; ret 4 */
msvc6::MsvcString *CC_THISCALL S4R_XmlElement_GatherChildTextTrimRight(XmlElement *self, msvc6::MsvcString *result); /* 0x5904F0; ret 4 */
msvc6::MsvcString *CC_THISCALL S4R_XmlElement_GatherChildTextTrimmed(XmlElement *self, msvc6::MsvcString *result); /* 0x593E00; ret 4 */
msvc6::MsvcString *CC_THISCALL S4R_XmlElement_GatherChildTextTrimmedUnlessFlag(XmlElement *self, msvc6::MsvcString *result); /* 0x591730; ret 4 */

} // namespace xml
} // namespace io

#endif
