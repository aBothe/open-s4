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
 * Not ported yet: the constructors 0x58F120 and 0x58F2B0 (see XmlNode.hpp), and the factory 0x58F660 (allocates 0x28 bytes).
 */
#ifndef S4R_IO_XML_XMLTEXTNODE_HPP
#define S4R_IO_XML_XMLTEXTNODE_HPP

#include "msvc6.h"
#include "msvc6_string.h"
#include "io/xml/XmlNode.hpp"

namespace io {
namespace xml {

class XmlTextNode : public XmlNode {
public:
    /* 0x58F260 (thiscall, no arguments; ret 0): the derived part of the destructor, then the base part (DestroyBase). */
    void DestroyBody();

    msvc6::MsvcString value; /* +0x18 (guess: the text of the node) */
};

static_assert(offsetof(XmlTextNode, value) == 0x18, "value");

/* thunks: the original calling conventions (the scalar deleting destructor returns this in eax) */
XmlTextNode *CC_THISCALL S4R_XmlTextNode_ScalarDeletingDtor(XmlTextNode *self, uint32_t flags); /* 0x58F240 */
void CC_THISCALL S4R_XmlTextNode_DestroyBody(XmlTextNode *self);                               /* 0x58F260 */

} // namespace xml
} // namespace io

#endif
