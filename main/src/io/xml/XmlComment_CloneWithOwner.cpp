/**
 * @file XmlComment_CloneWithOwner.cpp
 * @brief XmlComment::CloneWithOwner (0x592B70): the body of vtable 0x604DAC slot 4 (see XmlComment.hpp)
 * @details
 *   Function 0x592B70 of S4_Main.exe (thiscall, one stack argument: the owner list; ret 4; returns the clone in eax):
 *     storage = operator new(0x28)                                          (0x5B0242)
 *     if storage != 0:
 *       copy = this->CopyValue()        (virtual slot 1 of this node, 0x5928D0 for comments; hidden result)
 *       ConstructComment(storage, owner, &copy)                             (0x5927C0; returns this)
 *       copy is released (count byte, operator delete at 0 or 0xFF)
 *     else the result is null
 *   Unwind: before the copy exists, the storage is freed (state 0, 0x5BFCD0); while the copy exists, the copy is released
 *   and then the storage is freed (state 1, 0x5BFCDB); once the constructor is entered the storage belongs to it (state 2).
 */

#include "io/xml/XmlComment.hpp"
#include "UnwindGuard.hpp"

namespace io {
namespace xml {

namespace {
/* the size of an XmlComment object (the operator new argument of the original) */
constexpr uint32_t kXmlCommentSize = 0x28u;

/* the virtual slot 1 of a node: CopyValue, thiscall, one stack argument: the hidden result (ret 4; returns it) */
using CopyCommentValueFn = msvc6::MsvcString *(CC_THISCALL *)(void *self, msvc6::MsvcString *out);
} // namespace

/* 0x592B70 (thiscall, one stack argument: the owner list; ret 4; returns the new node in eax, or null) */
XmlComment *XmlComment::CloneWithOwner(game::COwnedObjectList *owner)
{
    void *const storage = msvc6::OperatorNew(kXmlCommentSize);
    if (storage == nullptr)
        return nullptr;
    /* the storage is freed only on a throw before the constructor runs (state 0 of the original) */
    msvc6::UnwindGuard releaseStorage([&] { msvc6::OperatorDelete(storage); });
    msvc6::MsvcString copiedValue;
    reinterpret_cast<CopyCommentValueFn>(VFUNC(this, 1))(this, &copiedValue);
    msvc6::UnwindGuard releaseCopy([&] { copiedValue.ReleaseShared(); });
    /* the constructor owns the storage from here on (state 2 of the original) */
    releaseStorage.Dismiss();
    XmlComment *const clone = reinterpret_cast<XmlComment *>(storage);
    clone->ConstructComment(owner, &copiedValue);
    return clone;
}

/* 0x592B70 is reached through the thunk of vtable slot 4 (0x592C20, original): this thunk is the hook entry */
XmlComment *CC_THISCALL S4R_XmlComment_CloneWithOwner(XmlComment *self, game::COwnedObjectList *owner)
{
    XmlComment *const clone = self->CloneWithOwner(owner);
    S4R_NO_TAIL_JUMP();
    return clone;
}

} // namespace xml
} // namespace io
