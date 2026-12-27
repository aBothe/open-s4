/*
 * XmlNamedNode: an XmlNode subclass whose vtable is 0x604D48 (guess: a named node of the XML reader; the RTTI name is not
 * mapped). It adds no fields: the layout is XmlNode's (name at +0x04, owner list at +0x14, size 0x18).
 *
 * Ported here:
 *   0x590740 Construct (thiscall, two stack arguments: the owner, the source; ret 8; returns this): XmlNode::Construct
 *            (0x58EF50), then the vtable 0x604D48.
 *   0x590760 ScalarDeletingDtor (thiscall, one stack argument: the flags; ret 4; returns this): the body 0x590780 (a jump to
 *            XmlNode::DestroyBase, 0x58F0B0), then operator delete when bit 0 of the flags is set.
 *
 * The vtable 0x604D48 is the base of the class with vtable 0x604D78 (its constructors 0x590DD0 and 0x590B40 call 0x590740).
 */
#ifndef S4R_IO_XML_XMLNAMEDNODE_HPP
#define S4R_IO_XML_XMLNAMEDNODE_HPP

#include "msvc6.h"
#include "msvc6_string.h"
#include "game/COwnedObjectList.hpp"
#include "io/xml/XmlNode.hpp"

namespace io {
namespace xml {

class XmlNamedNode : public XmlNode {
public:
    /* 0x590740 (thiscall, two stack arguments: the owner, the source; ret 8; returns this) */
    XmlNamedNode *Construct(game::COwnedObjectList *owner, const msvc6::MsvcString *source);

    /* 0x590760 (thiscall, one stack argument: the flags; ret 4; returns this) */
    XmlNamedNode *ScalarDeletingDtor(uint32_t flags);

    /* 0x590790 (slot 3 of the vtable 0x604D48, and of the vtables 0x604D60 and 0x604D78 that inherit this body; thiscall, one
     * stack argument: the node kind; ret 4; bool in al): kind == 5, the DOM ENTITY_REFERENCE_NODE type. The original's other path
     * calls 0x58F100, which only returns false. */
    static bool IsKind(uint32_t kind);
};

/* thunks: the original calling conventions (this in ecx; the stack arguments as the original; the callee pops them) */
XmlNamedNode *CC_THISCALL S4R_XmlNamedNode_Construct(XmlNamedNode *self, game::COwnedObjectList *owner,
                                                     const msvc6::MsvcString *source); /* 0x590740; ret 8 */
XmlNamedNode *CC_THISCALL S4R_XmlNamedNode_ScalarDeletingDtor(XmlNamedNode *self, uint32_t flags); /* 0x590760; ret 4 */
bool CC_THISCALL S4R_XmlNamedNode_IsKind(XmlNamedNode *self, uint32_t kind); /* 0x590790; ret 4 */

} // namespace xml
} // namespace io

#endif
