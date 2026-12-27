/**
 * @file XmlProcessingInstruction.cpp
 * @brief XmlProcessingInstruction: the processing-instruction node of the XML reader (guess; see XmlProcessingInstruction.hpp)
 * @details
 *   Function 0x5931C0 of S4_Main.exe (slot 3 of vtable 0x604DC4).
 */

#include "io/xml/XmlProcessingInstruction.hpp"
#include "UnwindGuard.hpp"

namespace io {
namespace xml {

namespace {
/* the DOM node type of a processing instruction (PROCESSING_INSTRUCTION_NODE) */
constexpr uint32_t kXmlProcessingInstructionKind = 7u;
/* the vtable of the processing instruction node */
constexpr uint32_t kXmlProcessingInstructionVtable = 0x00604DC4u;
} // namespace

/* 0x592DD0 (thiscall, three stack arguments: the owner list, the name, the value; ret 0xC; returns this). The original, in order:
 *   XmlNode base constructor(owner, name); value.allocator = source.allocator; value.ptr = 0; len = 0; res = 0;
 *   value.assign(source, 0, npos); vtable = 0x604DC4. A throw in the assign destroys the base part (XmlNode::DestroyBase). */
void XmlProcessingInstruction::ConstructInstruction(game::COwnedObjectList *owner, const msvc6::MsvcString *name,
                                                    const msvc6::MsvcString *source)
{
    XmlNode::Construct(owner, name);
    msvc6::UnwindGuard destroyBase([&] { DestroyBase(); });
    value.allocator = source->allocator;
    value.ptr = nullptr;
    value.len = 0;
    value.res = 0;
    value.Assign(*source);
    destroyBase.Dismiss();
    vtable = reinterpret_cast<void *>(kXmlProcessingInstructionVtable);
}

/* 0x592C30 (thiscall, two stack arguments: the name, the value; ret 8; returns this): the same, with the owner list of the global
 * 0x00A32A60 (XmlNode::DefaultOwnerList). */
void XmlProcessingInstruction::ConstructInstructionWithDefaultOwner(const msvc6::MsvcString *name, const msvc6::MsvcString *source)
{
    ConstructInstruction(XmlNode::DefaultOwnerList(), name, source);
}

XmlProcessingInstruction *CC_THISCALL S4R_XmlProcessingInstruction_ConstructInstruction(XmlProcessingInstruction *self,
                                                                                        game::COwnedObjectList *owner,
                                                                                        const msvc6::MsvcString *name,
                                                                                        const msvc6::MsvcString *value)
{
    self->ConstructInstruction(owner, name, value);
    S4R_NO_TAIL_JUMP();
    return self; /* the original returns this in eax */
}

XmlProcessingInstruction *CC_THISCALL S4R_XmlProcessingInstruction_ConstructInstructionWithDefaultOwner(
    XmlProcessingInstruction *self, const msvc6::MsvcString *name, const msvc6::MsvcString *value)
{
    self->ConstructInstructionWithDefaultOwner(name, value);
    S4R_NO_TAIL_JUMP();
    return self; /* the original returns this in eax */
}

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
