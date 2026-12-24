/**
 * @file XmlProcessingInstruction.cpp
 * @brief XmlProcessingInstruction: the processing-instruction node of the XML reader (guess; see XmlProcessingInstruction.hpp)
 * @details
 *   Function 0x5931C0 of S4_Main.exe (slot 3 of vtable 0x604DC4).
 */

#include "io/xml/XmlProcessingInstruction.hpp"

namespace io {
namespace xml {

namespace {
/* the DOM node type of a processing instruction (PROCESSING_INSTRUCTION_NODE) */
constexpr uint32_t kXmlProcessingInstructionKind = 7u;
} // namespace

/* 0x5931C0 (slot 3): kind == 7. The original returns al; the other path returns the false of 0x58F100. */
bool XmlProcessingInstruction::IsKind(uint32_t kind)
{
    return kind == kXmlProcessingInstructionKind;
}

/* 0x58E8E0 (thiscall, no arguments; ret 0): value released (count byte, operator delete at 0 or 0xFF; then cleared), and the
 * base part 0x58F0B0 (XmlNode::DestroyBase) runs last, so the vtable ends as XmlNode's. The derived vtable is not written here. */
void XmlProcessingInstruction::DestroyBody()
{
    value.ReleaseShared();
    DestroyBase();
}

bool CC_THISCALL S4R_XmlProcessingInstruction_IsKind(XmlProcessingInstruction *self, uint32_t kind)
{
    (void)self;
    return XmlProcessingInstruction::IsKind(kind);
}

/* 0x592DB0 (thiscall, one stack argument: the flags; ret 4; this in eax): the derived body, then operator delete when bit 0 of
 * the flags is set. */
XmlProcessingInstruction *CC_THISCALL S4R_XmlProcessingInstruction_ScalarDeletingDtor(XmlProcessingInstruction *self,
                                                                                      uint32_t flags)
{
    self->DestroyBody();
    if (flags & 1) {
        msvc6::OperatorDelete(self);
    }
    return self;
}

void CC_THISCALL S4R_XmlProcessingInstruction_DestroyBody(XmlProcessingInstruction *self)
{
    self->DestroyBody();
}

} // namespace xml
} // namespace io
