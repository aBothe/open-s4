/* io/xml/XmlCDataNode.hpp - the "#cdata-section" node of the XML reader (namespace io::xml; the name is a guess from the DOM
 * name of its base, "#cdata-section", the DOM name of a CDATA section).
 *
 * Derived from XmlNode. Vtable 0x604DDC (written by the constructors after the base constructor 0x58EF50). Layout, from the
 * constructors 0x5932A0 and 0x5933E0 (the destructor is not ported yet):
 *   +0x00..+0x17 XmlNode (vtable, name at +0x04, ownerList at +0x14)
 *   +0x18 value, a MsvcString (16 bytes): a copy of the text passed to the constructor (the guess: the section's text).
 *
 * Destructor, ported here:
 *   0x5933C0 ScalarDeletingDtor (thiscall, one stack argument: the flags; ret 4; returns this in eax): DestroyBody, then
 *            operator delete when bit 0 of the flags is set. Called from the vtable 0x604DDC, slot 0.
 *   0x58EA50 DestroyBody (thiscall, no arguments; ret 0): releases value (ReleaseShared, cleared), then XmlNode::DestroyBase.
 * Ported here:
 *   0x5933E0 ConstructCData (thiscall, two stack arguments: the owner list, the value; ret 8)
 *   0x5932A0 ConstructCDataWithDefaultOwner (thiscall, one stack argument: the value; ret 4). Same node, with the owner list
 *            read from the global 0x00A32A60 (XmlNode::DefaultOwnerList).
 * Both build the name "#cdata-section" in a temporary string, pass it to the base constructor, and release the temporary
 * right after it. The value is then copied (allocator byte, then assign(value, 0, npos)) and the vtable 0x604DDC is written last.
 */
#ifndef S4R_IO_XML_XMLCDATANODE_HPP
#define S4R_IO_XML_XMLCDATANODE_HPP

#include "msvc6.h"
#include "msvc6_string.h"
#include "game/COwnedObjectList.hpp"
#include "io/xml/XmlNode.hpp"
#include "io/xml/XmlTextWriter.hpp"

namespace io {
namespace xml {

class XmlCDataNode : public XmlNode {
public:
    /* 0x593790 (vtable 0x604DDC slot 4, reached through the thunk 0x593840; thiscall, one stack argument: the owner list; ret 4;
     * returns the new node, or null). The copy takes the value of this node through its virtual slot 1 (CopyValue). */
    XmlCDataNode *CloneWithOwner(game::COwnedObjectList *owner);

    /* 0x58EA50 (thiscall, no arguments; ret 0): the derived part of the destructor, then the base part (DestroyBase). */
    void DestroyBody();

    /* 0x5933E0 (thiscall, two stack arguments: owner, value; ret 8) */
    void ConstructCData(game::COwnedObjectList *owner, const msvc6::MsvcString *value);

    /* 0x5932A0 (thiscall, one stack argument: value; ret 4): the owner is XmlNode::DefaultOwnerList() */
    void ConstructCDataWithDefaultOwner(const msvc6::MsvcString *value);

    /* 0x593770 (slot 3 of vtable 0x604DDC, thiscall, one stack argument: the node kind; ret 4): kind == 4, the DOM
     * CDATA_SECTION_NODE type. The original's other path calls 0x58F100, which only returns false. */
    static bool IsKind(uint32_t kind);

    /* 0x5A2700 (vtable 0x604DDC slot 5; thiscall, one stack argument: the XML text writer; ret 4): writes "<![CDATA[", the value,
     * "]]>" to the writer's output, then the writer's line feed (FlushPending) and the level-leave (MarkLevelLeft). Enters a level first. */
    void Write(io::xml::XmlTextWriter *writer);

    msvc6::MsvcString value; /* +0x18 (guess: the text of the section) */
};

static_assert(offsetof(XmlCDataNode, value) == 0x18, "value");

/* thunks: the original calling conventions (this in ecx, the stack arguments as the original pushes them) */
XmlCDataNode *CC_THISCALL S4R_XmlCDataNode_ConstructCData(XmlCDataNode *self, game::COwnedObjectList *owner,
                                                 const msvc6::MsvcString *value); /* 0x5933E0; ret 8 */
XmlCDataNode *CC_THISCALL S4R_XmlCDataNode_ConstructCDataWithDefaultOwner(XmlCDataNode *self,
                                                                 const msvc6::MsvcString *value); /* 0x5932A0; ret 4 */
bool CC_THISCALL S4R_XmlCDataNode_IsKind(XmlCDataNode *self, uint32_t kind); /* 0x593770; ret 4 */
XmlCDataNode *CC_THISCALL S4R_XmlCDataNode_CloneWithOwner(XmlCDataNode *self, game::COwnedObjectList *owner); /* 0x593790; ret 4 */
/* thunks of the destructor: the scalar deleting destructor returns this in eax */
XmlCDataNode *CC_THISCALL S4R_XmlCDataNode_ScalarDeletingDtor(XmlCDataNode *self, uint32_t flags); /* 0x5933C0; ret 4 */
void CC_THISCALL S4R_XmlCDataNode_DestroyBody(XmlCDataNode *self);                                 /* 0x58EA50 */
void CC_THISCALL S4R_XmlCDataNode_Write(XmlCDataNode *self, io::xml::XmlTextWriter *writer); /* 0x5A2700; ret 4 */

} // namespace xml
} // namespace io

#endif
