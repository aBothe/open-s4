/* game/ai/taskforce/CAITaskForceMember.cpp - CAITaskForceMember (see CAITaskForceMember.hpp).
   CAITaskForceMember::Release (0x507EE0, thiscall, no arguments; ret 0): the destructor body of an object's AI record
   (ObjectBase::aiMember). The record leaves its task force (the owner's slot 6) and its entity info is deleted (the info's slot 0
   with 1); both pointers are cleared. Checked: checkrets 0 mismatches. */
#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForceMember.hpp"

namespace game::ai::taskforce {

/* 0x507EE0 */
void CAITaskForceMember::Release()
{
    if (owner) {
        ((void (CC_THISCALL *)(void *, void *))VFUNC(owner, 6))(owner, this);
        owner = nullptr;
    }

    if (info) {
        ((void (CC_THISCALL *)(void *, int))VFUNC(info, 0))(info, 1);
        info = nullptr;
    }
}

} /* namespace game::ai::taskforce */

void CC_THISCALL S4R_CAITaskForceMember_Release(game::ai::taskforce::CAITaskForceMember *self)
{
    self->Release();
}
