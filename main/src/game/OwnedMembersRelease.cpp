/* game/OwnedMembersRelease.cpp - 0x507EE0 (see the header). */
#include "msvc6.h"
#include "game/OwnedMembersRelease.hpp"
#include "game/ai/taskforce/CAITaskForceMember.hpp"

namespace game {

/* 0x507EE0 (thiscall, no arguments; ret 0) */
void ReleaseOwnedMembers(void *self)
{
    ai::taskforce::CAITaskForceMember &member = *static_cast<ai::taskforce::CAITaskForceMember *>(self);

    /* the object leaves its task force (slot 6, RemoveChild) */
    if (member.owner) {
        ((void (CC_THISCALL *)(void *, void *))VFUNC(member.owner, 6))(member.owner, self);
        member.owner = nullptr;
    }

    /* the entity info's slot 0 with 1 (the scalar deleting destructor) */
    if (member.info) {
        ((void (CC_THISCALL *)(void *, int))VFUNC(member.info, 0))(member.info, 1);
        member.info = nullptr;
    }
}

}

void CC_THISCALL S4R_ReleaseOwnedMembers(void *self)
{
    game::ReleaseOwnedMembers(self);
}
