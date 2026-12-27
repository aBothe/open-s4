/* io/xml/XmlEntityReference.hpp - the entity reference node of the XML reader (namespace io::xml; GUESS from the DOM node type 5,
 * ENTITY_REFERENCE_NODE: the kind check in slot 3 of its vtable answers true for 5).
 *
 * Derived from XmlNamedNode. Vtable 0x604D78. Layout, from 0x590B40, 0x590E30 and 0x5914A0; size 0x1C:
 *   +0x00..+0x17 XmlNode (vtable, name at +0x04, ownerList at +0x14)
 *   +0x18 character, one byte: the predefined character that the name stands for; 0 until ResolvePredefinedCharacter finds it.
 *
 * Ported here:
 *   0x590B40 ConstructWithDefaultOwner (thiscall, one stack argument: the name; ret 4; returns this): XmlNamedNode::Construct with
 *            the default owner list (0x590740), character = 0, vtable 0x604D78, then ResolvePredefinedCharacter. A name that is not a
 *            predefined entity is thrown: the exception object is an UnknownEntityException (0x594080, ported) and thrown with
 *            _CxxThrowException (0x5B0280, throw info 0x61D400). The base part is destroyed on the throw (XmlNode::DestroyBase).
 *   0x590E30 CreateChild (vtable 0x604D78 slot 4, reached through the thunk 0x590E90; thiscall, one stack argument: the owner, which the
 *            original never reads; ret 4; returns the child or null): operator new(0x1C), ConstructWithDefaultOwner(&name), then the
 *            child's character is set to this node's character. The storage is freed when the construction throws.
 *   0x5914A0 ResolvePredefinedCharacter (thiscall, no arguments; ret 0; bool in al): the name is looked up in the predefined entity
 *            table (PredefinedEntityTable::Map); the table is filled first when it is empty. Found: character = the table's character.
 */
#ifndef S4R_IO_XML_XMLENTITYREFERENCE_HPP
#define S4R_IO_XML_XMLENTITYREFERENCE_HPP

#include "msvc6.h"
#include "msvc6_string.h"
#include "game/COwnedObjectList.hpp"
#include "io/xml/XmlNamedNode.hpp"

namespace io {
namespace xml {

class XmlEntityReference : public XmlNamedNode {
public:
    /* 0x590B40 (thiscall, one stack argument: the name; ret 4; returns this) */
    XmlEntityReference *ConstructWithDefaultOwner(const msvc6::MsvcString *name);

    /* 0x590E30 (vtable slot 4 through 0x590E90; thiscall, one stack argument: the owner, not read; ret 4; returns the child or null) */
    XmlEntityReference *CreateChild(game::COwnedObjectList *owner);

    /* 0x5914A0 (thiscall, no arguments; ret 0; bool in al): looks the name up in the predefined entities and sets character on success */
    bool ResolvePredefinedCharacter();

    uint8_t character; /* +0x18 (the predefined character; 0 when none) */
};

static_assert(offsetof(XmlEntityReference, character) == 0x18, "character");
static_assert(sizeof(XmlEntityReference) == 0x1C, "size of the node");

/* thunks: the original calling conventions (this in ecx; the stack arguments as the original; the callee pops them) */
XmlEntityReference *CC_THISCALL S4R_XmlEntityReference_ConstructWithDefaultOwner(XmlEntityReference *self,
                                                                                 const msvc6::MsvcString *name); /* 0x590B40; ret 4 */
XmlEntityReference *CC_THISCALL S4R_XmlEntityReference_CreateChild(XmlEntityReference *self,
                                                                   game::COwnedObjectList *owner); /* 0x590E30; ret 4 */
bool CC_THISCALL S4R_XmlEntityReference_ResolvePredefinedCharacter(XmlEntityReference *self); /* 0x5914A0; ret 0 */

} // namespace xml
} // namespace io

#endif
