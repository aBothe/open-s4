/* io/xml/XmlFlaggedNamedNode.hpp - an XmlNamedNode subclass with one flag byte (namespace io::xml; the name is a guess).
 *
 * Derived from XmlNamedNode (vtable 0x604D48). Vtable 0x604D60 (written by the constructor 0x5908C0 after the base constructor
 * 0x590740). Slot 4 of the vtable is the factory 0x590AC0 (reached through the wrapper 0x590B30). The RTTI name is not mapped.
 * Layout, from 0x5908C0 and 0x590AC0; size 0x1C:
 *   +0x00..+0x17 XmlNode (vtable, name at +0x04, ownerList at +0x14)
 *   +0x18 flag, one byte (guess: a flag that the factory copies from its own object to the child it creates)
 *
 * Ported here:
 *   0x5908C0 ConstructFlagged (thiscall, two stack arguments: the owner list, the flag; ret 8; returns this): the base constructor
 *            with the run-time name (RunTimeName), the flag byte, then the vtable 0x604D60.
 *   0x590AC0 CreateChild (vtable 0x604D60 slot 4; thiscall, one stack argument: the owner list; ret 4; returns the child or null):
 *            storage = operator new(0x1C); child = ConstructFlagged(storage, owner, this->flag).
 * Not ported: the constructors 0x590B40 and 0x590DD0 (of the vtable 0x604D78 class, not this one).
 */
#ifndef S4R_IO_XML_XMLFLAGGEDNAMEDNODE_HPP
#define S4R_IO_XML_XMLFLAGGEDNAMEDNODE_HPP

#include "msvc6.h"
#include "game/COwnedObjectList.hpp"
#include "io/xml/XmlNamedNode.hpp"

namespace io {
namespace xml {

class XmlFlaggedNamedNode : public XmlNamedNode {
public:
    /* 0x5908C0 (thiscall, two stack arguments: the owner list, the flag; ret 8; returns this) */
    XmlFlaggedNamedNode *ConstructFlagged(game::COwnedObjectList *owner, uint8_t flag);

    /* 0x590AC0 (vtable 0x604D60 slot 4; thiscall, one stack argument: the owner list; ret 4; returns the child or null) */
    XmlFlaggedNamedNode *CreateChild(game::COwnedObjectList *owner);

    uint8_t flag; /* +0x18 (guess; see the header comment) */
};

static_assert(offsetof(XmlFlaggedNamedNode, flag) == 0x18, "flag");
static_assert(sizeof(XmlFlaggedNamedNode) == 0x1C, "size of the node");

/* thunks: the original calling conventions (this in ecx; the stack arguments as the original; the callee pops them) */
XmlFlaggedNamedNode *CC_THISCALL S4R_XmlFlaggedNamedNode_ConstructFlagged(XmlFlaggedNamedNode *self, game::COwnedObjectList *owner,
                                                                          uint32_t flag); /* 0x5908C0; ret 8 */
XmlFlaggedNamedNode *CC_THISCALL S4R_XmlFlaggedNamedNode_CreateChild(XmlFlaggedNamedNode *self,
                                                                     game::COwnedObjectList *owner); /* 0x590AC0; ret 4 */

} // namespace xml
} // namespace io

#endif
