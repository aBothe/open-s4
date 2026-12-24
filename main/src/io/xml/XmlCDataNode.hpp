/* io/xml/XmlCDataNode.hpp - the "#cdata-section" node of the XML reader (namespace io::xml; the name is a guess from the DOM
 * name of its base, "#cdata-section", the DOM name of a CDATA section).
 *
 * Derived from XmlNode. Vtable 0x604DDC (written by the constructors after the base constructor 0x58EF50). Layout, from the
 * constructors 0x5932A0 and 0x5933E0 (the destructor is not ported yet):
 *   +0x00..+0x17 XmlNode (vtable, name at +0x04, ownerList at +0x14)
 *   +0x18 value, a MsvcString (16 bytes): a copy of the text passed to the constructor (the guess: the section's text).
 *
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

namespace io {
namespace xml {

class XmlCDataNode : public XmlNode {
public:
    /* 0x5933E0 (thiscall, two stack arguments: owner, value; ret 8) */
    void ConstructCData(game::COwnedObjectList *owner, const msvc6::MsvcString *value);

    /* 0x5932A0 (thiscall, one stack argument: value; ret 4): the owner is XmlNode::DefaultOwnerList() */
    void ConstructCDataWithDefaultOwner(const msvc6::MsvcString *value);

    msvc6::MsvcString value; /* +0x18 (guess: the text of the section) */
};

static_assert(offsetof(XmlCDataNode, value) == 0x18, "value");

/* thunks: the original calling conventions (this in ecx, the stack arguments as the original pushes them) */
void CC_THISCALL S4R_XmlCDataNode_ConstructCData(XmlCDataNode *self, game::COwnedObjectList *owner,
                                                 const msvc6::MsvcString *value); /* 0x5933E0; ret 8 */
void CC_THISCALL S4R_XmlCDataNode_ConstructCDataWithDefaultOwner(XmlCDataNode *self,
                                                                 const msvc6::MsvcString *value); /* 0x5932A0; ret 4 */

} // namespace xml
} // namespace io

#endif
