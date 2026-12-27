/* io/xml/XmlProcessingInstruction.hpp - the processing-instruction node of the XML reader (namespace io::xml; GUESS from the DOM
 * node type 7, PROCESSING_INSTRUCTION_NODE).
 *
 * Derived from XmlNode. Vtable 0x604DC4. Its constructors are ported here (0x592DD0 and 0x592C30); the kind check is ported too:
 * the slot 3 of the vtable 0x604DC4. The class is a guess until the RTTI name is found.
 *
 * Layout, from the constructors 0x592DD0 and 0x592C30 and the destructor 0x58E8E0:
 *   +0x00..+0x17 XmlNode (vtable, name at +0x04, ownerList at +0x14)
 *   +0x18 value, a MsvcString (16 bytes); released by DestroyBody. Its meaning is a guess (the text of the instruction).
 *
 * Ported here:
 *   0x592DB0 ScalarDeletingDtor (thiscall, one stack argument: the flags; ret 4; returns this in eax): DestroyBody, then
 *            operator delete when bit 0 of the flags is set. Called from the vtable 0x604DC4, slot 0.
 *   0x58E8E0 DestroyBody (thiscall, no arguments; ret 0): releases value (ReleaseShared, cleared), then XmlNode::DestroyBase.
 *   0x5931C0 IsKind (slot 3 of vtable 0x604DC4; thiscall, one stack argument: the kind; ret 4): kind == 7
 *            (PROCESSING_INSTRUCTION_NODE). The original's other path calls 0x58F100, which only returns false.
 */
#ifndef S4R_IO_XML_XMLPROCESSINGINSTRUCTION_HPP
#define S4R_IO_XML_XMLPROCESSINGINSTRUCTION_HPP

#include "msvc6.h"
#include "msvc6_string.h"
#include "io/xml/XmlNode.hpp"
#include "io/xml/XmlTextWriter.hpp"

namespace io {
namespace xml {

class XmlProcessingInstruction : public XmlNode {
public:
    /* 0x592DD0 (thiscall, three stack arguments: the owner list, the name, the value; ret 0xC; returns this): the base constructor
     * 0x58EF50 takes the owner and the name; then the value is copied and the vtable 0x604DC4 is written. */
    void ConstructInstruction(game::COwnedObjectList *owner, const msvc6::MsvcString *name, const msvc6::MsvcString *value);

    /* 0x592C30 (thiscall, two stack arguments: the name, the value; ret 8; returns this): the same, with the owner list of the global
     * 0x00A32A60 (XmlNode::DefaultOwnerList). */
    void ConstructInstructionWithDefaultOwner(const msvc6::MsvcString *name, const msvc6::MsvcString *value);

    /* 0x5931E0 (vtable 0x604DC4 slot 4, reached through the thunk 0x593290; thiscall, one stack argument: the owner list; ret 4;
     * returns the new node, or null). The copy takes the value of this node through its virtual slot 1 (CopyValue); the name is
     * a copy of this node's name (ConstructInstruction takes this node's name at +0x04). */
    XmlProcessingInstruction *CloneWithOwner(game::COwnedObjectList *owner);

    /* 0x58E8E0 (thiscall, no arguments; ret 0): the derived part of the destructor, then the base part (DestroyBase). */
    void DestroyBody();

    /* 0x5931C0 (slot 3; thiscall, one stack argument: the kind; ret 4): kind == 7 */
    static bool IsKind(uint32_t kind);

    /* 0x5A24A0 (vtable 0x604DC4 slot 5; thiscall, one stack argument: the XML text writer; ret 4): writes "<?", the name, then
     * " " and the value when the value is not empty, "?>" to the writer's output; then the writer's line feed (FlushPending) and
     * the level-leave (MarkLevelLeft). Enters a level first. */
    void Write(io::xml::XmlTextWriter *writer);

    msvc6::MsvcString value; /* +0x18 (guess: the text of the instruction) */
};

static_assert(offsetof(XmlProcessingInstruction, value) == 0x18, "value");

/* thunk: the original calling convention (this in ecx, the kind as the one stack argument; ret 4) */
bool CC_THISCALL S4R_XmlProcessingInstruction_IsKind(XmlProcessingInstruction *self, uint32_t kind); /* 0x5931C0; ret 4 */
XmlProcessingInstruction *CC_THISCALL S4R_XmlProcessingInstruction_ConstructInstruction(XmlProcessingInstruction *self,
                                                                                        game::COwnedObjectList *owner,
                                                                                        const msvc6::MsvcString *name,
                                                                                        const msvc6::MsvcString *value); /* 0x592DD0; ret 0xC */
XmlProcessingInstruction *CC_THISCALL S4R_XmlProcessingInstruction_ConstructInstructionWithDefaultOwner(
    XmlProcessingInstruction *self, const msvc6::MsvcString *name, const msvc6::MsvcString *value); /* 0x592C30; ret 8 */
XmlProcessingInstruction *CC_THISCALL S4R_XmlProcessingInstruction_CloneWithOwner(XmlProcessingInstruction *self,
                                                                                   game::COwnedObjectList *owner); /* 0x5931E0; ret 4 */
/* thunks of the destructor: the scalar deleting destructor returns this in eax */
XmlProcessingInstruction *CC_THISCALL S4R_XmlProcessingInstruction_ScalarDeletingDtor(XmlProcessingInstruction *self,
                                                                                      uint32_t flags); /* 0x592DB0; ret 4 */
void CC_THISCALL S4R_XmlProcessingInstruction_DestroyBody(XmlProcessingInstruction *self);               /* 0x58E8E0 */
void CC_THISCALL S4R_XmlProcessingInstruction_Write(XmlProcessingInstruction *self, io::xml::XmlTextWriter *writer); /* 0x5A24A0; ret 4 */

} // namespace xml
} // namespace io

#endif
