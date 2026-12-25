/**
 * @file AttDefaultList.cpp
 * @brief AttDefaultList: the default-value list of an attribute definition (guess; see AttDefaultList.hpp)
 * @details
 *   Functions 0x590490, 0x5904B0 and 0x5904D0 of S4_Main.exe.
 */

#include "io/xml/AttDefaultList.hpp"

namespace io {
namespace xml {

namespace {
/* the vtable the constructor writes over the base's 0x604D18 */
constexpr uintptr_t kAttDefaultListVtable = 0x00604D30u;
/* the vtable slot the forwarder calls (slot 2; the slots count from 0) */
constexpr unsigned kForwardTargetSlot = 2;
/* the flag bit of a scalar deleting destructor that frees the object */
constexpr uint32_t kDeleteFlag = 1u;
} // namespace

/* 0x590490 (thiscall, owner and source; ret 8; returns this): the base constructor, then the vtable */
AttDefaultList *AttDefaultList::Construct(game::COwnedObjectList *owner, const msvc6::MsvcString *source)
{
    COwnedObjectList::Construct(owner, source);
    vtable = reinterpret_cast<void *>(kAttDefaultListVtable);
    return this;
}

/* 0x5904B0 (thiscall, the flags; ret 4; returns this): the base destructor body, then operator delete when bit 0 is set */
AttDefaultList *AttDefaultList::ScalarDeletingDtor(uint32_t flags)
{
    DestroyBody();
    if ((flags & kDeleteFlag) != 0) {
        msvc6::OperatorDelete(this);
    }
    return this;
}

/* 0x5904D0 (slot 1; thiscall, one argument; ret 4): slot 2 is called with the argument, the argument is returned */
uint32_t AttDefaultList::ForwardSlot2(uint32_t argument)
{
    reinterpret_cast<void(CC_THISCALL *)(void *, uint32_t)>(VFUNC(this, kForwardTargetSlot))(this, argument);
    return argument;
}

AttDefaultList *CC_THISCALL S4R_AttDefaultList_Construct(AttDefaultList *self, game::COwnedObjectList *owner,
                                                         const msvc6::MsvcString *source)
{
    AttDefaultList *const result = self->Construct(owner, source);
    S4R_NO_TAIL_JUMP();
    return result;
}

AttDefaultList *CC_THISCALL S4R_AttDefaultList_ScalarDeletingDtor(AttDefaultList *self, uint32_t flags)
{
    AttDefaultList *const result = self->ScalarDeletingDtor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_AttDefaultList_ForwardSlot2(AttDefaultList *self, uint32_t argument)
{
    const uint32_t result = self->ForwardSlot2(argument);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
