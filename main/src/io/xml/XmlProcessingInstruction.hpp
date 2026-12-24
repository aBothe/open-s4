/* io/xml/XmlProcessingInstruction.hpp - the processing-instruction node of the XML reader (namespace io::xml; GUESS from the DOM
 * node type 7, PROCESSING_INSTRUCTION_NODE).
 *
 * Derived from XmlNode. Only its kind check is ported: the slot 3 of the vtable 0x604DC4 (the class's own vtable is not
 * mapped, the constructors are not ported). The class is a guess until the constructors show the real name.
 *
 * Layout, from the destructor 0x58E8E0 (the constructor is not ported):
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

namespace io {
namespace xml {

class XmlProcessingInstruction : public XmlNode {
public:
    /* 0x58E8E0 (thiscall, no arguments; ret 0): the derived part of the destructor, then the base part (DestroyBase). */
    void DestroyBody();

    /* 0x5931C0 (slot 3; thiscall, one stack argument: the kind; ret 4): kind == 7 */
    static bool IsKind(uint32_t kind);

    msvc6::MsvcString value; /* +0x18 (guess: the text of the instruction) */
};

static_assert(offsetof(XmlProcessingInstruction, value) == 0x18, "value");

/* thunk: the original calling convention (this in ecx, the kind as the one stack argument; ret 4) */
bool CC_THISCALL S4R_XmlProcessingInstruction_IsKind(XmlProcessingInstruction *self, uint32_t kind); /* 0x5931C0; ret 4 */
/* thunks of the destructor: the scalar deleting destructor returns this in eax */
XmlProcessingInstruction *CC_THISCALL S4R_XmlProcessingInstruction_ScalarDeletingDtor(XmlProcessingInstruction *self,
                                                                                      uint32_t flags); /* 0x592DB0; ret 4 */
void CC_THISCALL S4R_XmlProcessingInstruction_DestroyBody(XmlProcessingInstruction *self);               /* 0x58E8E0 */

} // namespace xml
} // namespace io

#endif
