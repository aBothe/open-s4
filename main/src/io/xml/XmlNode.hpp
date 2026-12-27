/* io/xml/XmlNode.hpp - XmlNode (namespace io::xml; the name is a guess from the DOM-like node tags, "#text" for the text nodes).
 *
 * Base of the XML node classes. Vtable 0x604CE8 (the base; the base constructor 0x58EF50 and the base body 0x58F0B0 write it).
 *
 * Layout, from 0x58EF50 (constructor), 0x58F0B0 (DestroyBase) and 0x58F110 (RemoveFromOwner); size 0x18 (XmlTextNode puts its
 * own string at +0x18 and the original allocates 0x28 for it, 0x58F660):
 *   +0x00 vtable (0x604CE8)
 *   +0x04 name, a MsvcString (16 bytes: allocator byte, ptr, len, res); released by DestroyBase
 *   +0x14 ownerList, a game::COwnedObjectList * (guess: the list that owns the node; RemoveFromOwner removes the node from it)
 *
 * Ported here:
 *   0x58F090 ScalarDeletingDtor (thiscall, one stack argument: the flags; ret 4; returns this in eax): DestroyBase, then
 *            operator delete when bit 0 of the flags is set.
 *   0x58F0B0 DestroyBase (thiscall, no arguments; ret 0): vtable = XmlNode, name released (ReleaseShared), ptr/len/res cleared.
 *   0x58F110 RemoveFromOwner (thiscall, no arguments; ret 0): ownerList->Remove(this) (0x590090, ported as COwnedObjectList::Remove).
 *   0x58EF50 Construct (thiscall, two stack arguments: the owner list, the name source; ret 8): the base constructor.
 * Ported by the derived classes: 0x58F2B0 (XmlTextNode::ConstructText), 0x58F660 (XmlTextNode::CloneWithOwner),
 *   0x5927C0 and 0x592680 (XmlComment), 0x592DD0 and 0x592C30 (XmlProcessingInstruction), the start-up objects 0x58E3B0 ...
 *   0x58E760 (XmlTypeTokens.cpp).
 * Not ported yet:
 *   0x58F120 (the other constructor of XmlTextNode's vtable, which builds "#text" and calls 0x58EF50),
 *   0x58F100 (returns false; stdcall, one argument; the class of its caller is not known yet),
 *   0x58F6D0 (wrapper of 0x58F660, the slot 4 of XmlTextNode's vtable; it only passes the argument on).
 *   0x58F6E0 / 0x58F740 are the COwnedObjectList constructor and destructor, not XmlNode.
 */
#ifndef S4R_IO_XML_XMLNODE_HPP
#define S4R_IO_XML_XMLNODE_HPP

#include "msvc6.h"
#include "msvc6_string.h"
#include "game/COwnedObjectList.hpp"

namespace io {
namespace xml {

class XmlNode {
public:
    /* 0x58EF50 (thiscall, two stack arguments: the owner list (first), the name source (second) - the owner is the first
     * parameter; ret 8): the base constructor. The name is a copy of the source (allocator byte, then assign(source, 0, npos)),
     * the owner list is stored at +0x14, and the vtable 0x604CE8 is written last. */
    void Construct(game::COwnedObjectList *owner, const msvc6::MsvcString *source);

    /* The global at 0x00A32A60 holds the owner list that the document-level nodes are created with (guess: the list of the
     * XML document; the original reads it for the "#cdata-section" nodes of 0x5932A0 and 0x5933E0 and the document node). */
    static game::COwnedObjectList *DefaultOwnerList();

    /* 0x58F0B0 (thiscall, no arguments; ret 0): the base part of the destructor. Writes the vtable, releases the name
     * (msvc6::MsvcString::ReleaseShared: count byte in front of the buffer, operator delete at count 0 or 0xFF) and clears it. */
    void DestroyBase();

    /* 0x58F110 (thiscall, no arguments; ret 0): removes this node from its owner list (the list's Remove, 0x590090). */
    void RemoveFromOwner();

    void *vtable;                              /* +0x00: 0x604CE8 */
    msvc6::MsvcString name;                    /* +0x04 */
    game::COwnedObjectList *ownerList;         /* +0x14 (guess: owner list; see the header comment) */
};

static_assert(offsetof(XmlNode, name) == 0x04, "name");
static_assert(offsetof(XmlNode, ownerList) == 0x14, "ownerList");

/* thunks: the original calling conventions (the scalar deleting destructor returns this in eax) */
XmlNode *CC_THISCALL S4R_XmlNode_ScalarDeletingDtor(XmlNode *self, uint32_t flags); /* 0x58F090 */
void CC_THISCALL S4R_XmlNode_DestroyBase(XmlNode *self);                           /* 0x58F0B0 */
void CC_THISCALL S4R_XmlNode_RemoveFromOwner(XmlNode *self);                       /* 0x58F110 */
XmlNode *CC_THISCALL S4R_XmlNode_Construct(XmlNode *self, game::COwnedObjectList *owner,
                                       const msvc6::MsvcString *source);           /* 0x58EF50; ret 8 */

} // namespace xml
} // namespace io

#endif
