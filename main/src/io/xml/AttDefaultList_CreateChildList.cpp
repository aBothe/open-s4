/**
 * @file AttDefaultList_CreateChildList.cpp
 * @brief AttDefaultList::CreateChildList (0x5906B0): the body of vtable 0x604D30 slot 4 (see AttDefaultList.hpp)
 * @details
 *   Function 0x5906B0 of S4_Main.exe (thiscall, one stack argument: the owner; ret 4; returns the child in eax):
 *     storage = operator new(0x2C)                              (0x5B0242, cdecl)
 *     child   = storage != 0 ? AttDefaultList::Construct(storage, owner, &name) : 0   (0x590490)
 *     owned   = (child != 0)                                    (OwnedNodePtr, see OwnedNodePtr.hpp)
 *     PushResultsTo(child)                                      (0x58F860, thiscall, this list)
 *     owned is released on the normal path: the child is returned
 *   On a throw: before the child is owned, the storage is freed (operator delete 0x5AFEF6); after it, the child is deleted
 *   through its slot 0 with flag 1 (the original's state-1 unwind action at 0x58DF40, the OwnedNodePtr destructor).
 */

#include "io/xml/AttDefaultList.hpp"
#include "io/xml/OwnedNodePtr.hpp"
#include "UnwindGuard.hpp"

namespace io {
namespace xml {

namespace {
/* the size of an AttDefaultList object (the operator new argument of the original) */
constexpr uint32_t kAttDefaultListSize = 0x2Cu;
} // namespace

/* 0x5906B0 (thiscall, one stack argument: the owner; ret 4; returns the child in eax, or null) */
AttDefaultList *AttDefaultList::CreateChildList(game::COwnedObjectList *owner)
{
    void *const storage = msvc6::OperatorNew(kAttDefaultListSize);
    /* frees the storage when the construction throws (the original's state-0 unwind action) */
    msvc6::UnwindGuard releaseStorage([&] { msvc6::OperatorDelete(storage); });
    AttDefaultList *child = nullptr;
    if (storage != nullptr) {
        child = reinterpret_cast<AttDefaultList *>(storage)->Construct(owner, &name);
    }
    releaseStorage.Dismiss();

    /* the child is owned while the results are pushed to it; the normal path hands it to the caller */
    OwnedNodePtr ownedChild;
    ownedChild.Set(child);
    PushResultsTo(child);
    ownedChild.Release();
    return child;
}

/* 0x5906B0 is reached through the thunk of vtable slot 4 (0x590730, original): this thunk is the hook entry */
AttDefaultList *CC_THISCALL S4R_AttDefaultList_CreateChildList(AttDefaultList *self, game::COwnedObjectList *owner)
{
    AttDefaultList *const result = self->CreateChildList(owner);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
