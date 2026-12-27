/* io/xml/XmlTextNode.hpp - XmlTextNode (namespace io::xml; the name is a guess: the base name is "#text", the DOM name of a text
 * node, and the node has one more string, its value).
 *
 * Derived from XmlNode. Vtable 0x604D00 (written by the derived constructors 0x58F120 and 0x58F2B0 after the base constructor
 * 0x58EF50). Layout, from the destructor 0x58F260 and the constructors:
 *   +0x00..+0x17 XmlNode (vtable, name at +0x04, ownerList at +0x14)
 *   +0x18 value, a MsvcString (16 bytes); released by DestroyBody. Its meaning is a guess (the text of the node).
 *
 * Ported here:
 *   0x58F240 ScalarDeletingDtor (thiscall, one stack argument: the flags; ret 4; returns this in eax): DestroyBody, then
 *            operator delete when bit 0 of the flags is set.
 *   0x58F260 DestroyBody (thiscall, no arguments; ret 0): releases value (ReleaseShared, cleared), then XmlNode::DestroyBase.
 *   0x58F3C0 and 0x58F500 CopyValue (virtual slots 1 and 2 of 0x604D00; thiscall, hidden result, ret 4): copy of value.
 *   0x58F640 IsNodeType (virtual slot 3; thiscall, ret 4): true for type 3 only.
 *   0x5A17A0 Write (virtual slot 5, vtable 0x604D14; thiscall, one stack argument: the writer; ret 4): the value with each quote
 *            written as "&quote;", in XmlTextNode_Write.cpp.
 * Constructed here: 0x58F2B0 (ConstructText) and the clone of slot 4, 0x58F660 (CloneWithOwner, allocates 0x28 bytes).
 *   0x58F120 is the other constructor of this vtable; it is not ported yet (XmlNode.hpp).
 */
#ifndef S4R_IO_XML_XMLTEXTNODE_HPP
#define S4R_IO_XML_XMLTEXTNODE_HPP

#include "msvc6.h"
#include "msvc6_string.h"
#include "io/xml/XmlNode.hpp"
#include "io/xml/XmlTextWriter.hpp"

namespace io {
namespace xml {

class XmlTextNode : public XmlNode {
public:
    /* 0x58F260 (thiscall, no arguments; ret 0): the derived part of the destructor, then the base part (DestroyBase). */
    void DestroyBody();

    /* 0x58F2B0 (thiscall, two stack arguments: the owner list, the value; ret 8; returns this): the name "#text" is built in a
     * temporary and passed to the base constructor 0x58EF50 (XmlNode::Construct); then the value is copied and the vtable 0x604D00
     * is written. */
    XmlTextNode *ConstructText(game::COwnedObjectList *owner, const msvc6::MsvcString *source);

    /* 0x58F660 (vtable 0x604D00 slot 4, reached through the wrapper 0x58F6D0; thiscall, one stack argument: the owner list; ret 4;
     * returns the new node in eax, or null when the allocation returns null). The copy takes the value of this node. */
    XmlTextNode *CloneWithOwner(game::COwnedObjectList *owner);

    /* 0x58F3C0 (virtual slot 1) and 0x58F500 (slot 2), identical bodies (thiscall, one stack argument: the hidden result
     * buffer; ret 4; returns it in eax): the value is copied into the result (allocator byte, then assign(value, 0, npos)). */
    msvc6::MsvcString *CopyValue(msvc6::MsvcString *out) const;

    /* 0x58F640 (virtual slot 3; thiscall, one stack argument: the DOM node type; ret 4; bool in al): true only for type 3,
     * the DOM TEXT_NODE type. The original calls 0x58F100 (returns false) for every other type; that result is folded in here. */
    bool IsNodeType(uint32_t type) const;

    /* 0x5A17A0 (vtable 0x604D00 slot 5; thiscall, one stack argument: the XML text writer; ret 4): writes the value to the writer's
     * output with each quote character replaced by "&quote;". A single space is skipped unless the writer is suspended. */
    void Write(io::xml::XmlTextWriter *writer);

    msvc6::MsvcString value; /* +0x18 (guess: the text of the node) */
};

static_assert(offsetof(XmlTextNode, value) == 0x18, "value");

/* thunks: the original calling conventions (the scalar deleting destructor returns this in eax) */
XmlTextNode *CC_THISCALL S4R_XmlTextNode_ScalarDeletingDtor(XmlTextNode *self, uint32_t flags); /* 0x58F240 */
void CC_THISCALL S4R_XmlTextNode_DestroyBody(XmlTextNode *self);                               /* 0x58F260 */
msvc6::MsvcString *CC_THISCALL S4R_XmlTextNode_CopyValue(XmlTextNode *self, msvc6::MsvcString *out); /* 0x58F3C0 and 0x58F500; ret 4 */
bool CC_THISCALL S4R_XmlTextNode_IsNodeType(XmlTextNode *self, uint32_t type);                   /* 0x58F640; ret 4 */
void CC_THISCALL S4R_XmlTextNode_Write(XmlTextNode *self, io::xml::XmlTextWriter *writer);     /* 0x5A17A0; ret 4 */
XmlTextNode *CC_THISCALL S4R_XmlTextNode_ConstructText(XmlTextNode *self, game::COwnedObjectList *owner,
                                                       const msvc6::MsvcString *source);     /* 0x58F2B0; ret 8 */
XmlTextNode *CC_THISCALL S4R_XmlTextNode_CloneWithOwner(XmlTextNode *self, game::COwnedObjectList *owner); /* 0x58F660; ret 4 */

} // namespace xml
} // namespace io

#endif
