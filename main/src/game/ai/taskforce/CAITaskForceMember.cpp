/* game/ai/taskforce/CAITaskForceMember.cpp - CAITaskForceMember (see CAITaskForceMember.hpp). */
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
