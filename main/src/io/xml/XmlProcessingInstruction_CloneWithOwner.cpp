/**
 * @file XmlProcessingInstruction_CloneWithOwner.cpp
 * @brief XmlProcessingInstruction::CloneWithOwner (0x5931E0): the body of vtable 0x604DC4 slot 4 (see XmlProcessingInstruction.hpp)
 * @details
 *   Function 0x5931E0 of S4_Main.exe (thiscall, one stack argument: the owner list; ret 4; returns the clone in eax):
 *     storage = operator new(0x28)                                          (0x5B0242)
 *     if storage != 0:
 *       copy = this->CopyValue()        (virtual slot 1 of this node; hidden result)
 *       ConstructInstruction(storage, owner, &this->name, &copy)            (0x592DD0; returns this)
 *       copy is released
 *     else the result is null
 *   The unwind actions are the same as for the comment clone (0x5BFD40 frees the storage, 0x5BFD4B releases the copy).
 */

#include "io/xml/XmlProcessingInstruction.hpp"
#include "UnwindGuard.hpp"

namespace io {
namespace xml {

namespace {
/* the size of an XmlProcessingInstruction object (the operator new argument of the original) */
constexpr uint32_t kXmlProcessingInstructionSize = 0x28u;

/* the virtual slot 1 of a node: CopyValue, thiscall, one stack argument: the hidden result (ret 4; returns it) */
using CopyInstructionValueFn = msvc6::MsvcString *(CC_THISCALL *)(void *self, msvc6::MsvcString *out);
} // namespace

/* 0x5931E0 (thiscall, one stack argument: the owner list; ret 4; returns the new node in eax, or null) */
XmlProcessingInstruction *XmlProcessingInstruction::CloneWithOwner(game::COwnedObjectList *owner)
{
    void *const storage = msvc6::OperatorNew(kXmlProcessingInstructionSize);
    if (storage == nullptr)
        return nullptr;
    /* the storage is freed only on a throw before the constructor runs */
    msvc6::UnwindGuard releaseStorage([&] { msvc6::OperatorDelete(storage); });
    msvc6::MsvcString copiedValue;
    reinterpret_cast<CopyInstructionValueFn>(VFUNC(this, 1))(this, &copiedValue);
    msvc6::UnwindGuard releaseCopy([&] { copiedValue.ReleaseShared(); });
    /* the constructor owns the storage from here on */
    releaseStorage.Dismiss();
    XmlProcessingInstruction *const clone = reinterpret_cast<XmlProcessingInstruction *>(storage);
    clone->ConstructInstruction(owner, &name, &copiedValue);
    return clone;
}

/* 0x5931E0 is reached through the thunk of vtable slot 4 (0x593290, original): this thunk is the hook entry */
XmlProcessingInstruction *CC_THISCALL S4R_XmlProcessingInstruction_CloneWithOwner(XmlProcessingInstruction *self,
                                                                                   game::COwnedObjectList *owner)
{
    XmlProcessingInstruction *const clone = self->CloneWithOwner(owner);
    S4R_NO_TAIL_JUMP();
    return clone;
}

} // namespace xml
} // namespace io
