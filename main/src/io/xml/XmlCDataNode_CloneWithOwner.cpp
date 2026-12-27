/**
 * @file XmlCDataNode_CloneWithOwner.cpp
 * @brief XmlCDataNode::CloneWithOwner (0x593790): the body of vtable 0x604DDC slot 4 (see XmlCDataNode.hpp)
 * @details
 *   Function 0x593790 of S4_Main.exe (thiscall, one stack argument: the owner list; ret 4; returns the clone in eax):
 *     storage = operator new(0x28)                                          (0x5B0242)
 *     if storage != 0:
 *       copy = this->CopyValue()        (virtual slot 1 of this node; hidden result)
 *       ConstructCData(storage, owner, &copy)                               (0x5933E0; returns this)
 *       copy is released
 *     else the result is null
 *   The unwind actions are the same as for the comment clone (0x5BFDB0 frees the storage, 0x5BFDBB releases the copy).
 */

#include "io/xml/XmlCDataNode.hpp"
#include "UnwindGuard.hpp"

namespace io {
namespace xml {

namespace {
/* the size of an XmlCDataNode object (the operator new argument of the original) */
constexpr uint32_t kXmlCDataNodeSize = 0x28u;

/* the virtual slot 1 of a node: CopyValue, thiscall, one stack argument: the hidden result (ret 4; returns it) */
using CopyCDataValueFn = msvc6::MsvcString *(CC_THISCALL *)(void *self, msvc6::MsvcString *out);
} // namespace

/* 0x593790 (thiscall, one stack argument: the owner list; ret 4; returns the new node in eax, or null) */
XmlCDataNode *XmlCDataNode::CloneWithOwner(game::COwnedObjectList *owner)
{
    void *const storage = msvc6::OperatorNew(kXmlCDataNodeSize);
    if (storage == nullptr)
        return nullptr;
    /* the storage is freed only on a throw before the constructor runs */
    msvc6::UnwindGuard releaseStorage([&] { msvc6::OperatorDelete(storage); });
    msvc6::MsvcString copiedValue;
    reinterpret_cast<CopyCDataValueFn>(VFUNC(this, 1))(this, &copiedValue);
    msvc6::UnwindGuard releaseCopy([&] { copiedValue.ReleaseShared(); });
    /* the constructor owns the storage from here on */
    releaseStorage.Dismiss();
    XmlCDataNode *const clone = reinterpret_cast<XmlCDataNode *>(storage);
    clone->ConstructCData(owner, &copiedValue);
    return clone;
}

/* 0x593790 is reached through the thunk of vtable slot 4 (0x593840, original): this thunk is the hook entry */
XmlCDataNode *CC_THISCALL S4R_XmlCDataNode_CloneWithOwner(XmlCDataNode *self, game::COwnedObjectList *owner)
{
    XmlCDataNode *const clone = self->CloneWithOwner(owner);
    S4R_NO_TAIL_JUMP();
    return clone;
}

} // namespace xml
} // namespace io
