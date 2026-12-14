/* game/OwnedMembersRelease.cpp - 0x507EE0 (see the header). */
#include "msvc6.h"
#include "game/OwnedMembersRelease.hpp"

namespace game {

/* 0x507EE0 (thiscall, no arguments; ret 0) */
void ReleaseOwnedMembers(void *self)
{
    void **members = static_cast<void **>(self);

    /* +0x08: the object's virtual slot 0x18 with self as argument; then the member is zeroed */
    void *first = members[2];
    if (first) {
        ((void (CC_THISCALL *)(void *, void *))VFUNC(first, 6))(first, self); /* [eax+0x18] = slot 6 */
        members[2] = nullptr;
    }

    /* +0x14: the object's virtual slot 0 with 1 as argument (scalar deleting destructor); then zeroed */
    void *second = members[5];
    if (second) {
        ((void (CC_THISCALL *)(void *, int))VFUNC(second, 0))(second, 1);
        members[5] = nullptr;
    }
}

}

void CC_THISCALL S4R_ReleaseOwnedMembers(void *self)
{
    game::ReleaseOwnedMembers(self);
}
