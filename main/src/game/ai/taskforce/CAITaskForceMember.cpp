/* game/ai/taskforce/CAITaskForceMember.cpp - CAITaskForceMember (see CAITaskForceMember.hpp).
   CAITaskForceMember::Release (0x507EE0, thiscall, no arguments; ret 0): the destructor body of an object's AI record
   (ObjectBase::aiMember). The record leaves its task force (the owner's slot 6) and its entity info is deleted (the info's slot 0
   with 1); both pointers are cleared. Checked: checkrets 0 mismatches. */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForceMember.hpp"
#include "game/ai/entities/CAIEntityInfoEx.hpp"
#include "game/ai/entities/CAIEntityInfoTower.hpp"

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

/* 0x507F10 (thiscall, one stack argument: the kind; ret 4): the holder's setter (see CAITaskForceMember.hpp). The kind of the
   info is the byte at +4 (the info is a CAIEntityInfoTower in every case the code makes; the base has no data). */
entities::CAIEntityInfoEx *CAITaskForceMember::SetInfo(uint32_t kind)
{
    if (info != nullptr) {
        const entities::CAIEntityInfoTower *current = reinterpret_cast<const entities::CAIEntityInfoTower *>(info);
        if (static_cast<uint32_t>(current->kind) == kind)
            return info;
        ((void (CC_THISCALL *)(void *, int))VFUNC(info, 0))(info, 1);
        info = nullptr;
    }
    info = entities::CAIEntityInfoTower::Create(kind);
    return info;
}

} /* namespace game::ai::taskforce */

void CC_THISCALL S4R_CAITaskForceMember_Release(game::ai::taskforce::CAITaskForceMember *self)
{
    self->Release();
}

/* 0x507F10: thunk to CAITaskForceMember::SetInfo (thiscall, one stack argument; ret 4) */
game::ai::entities::CAIEntityInfoEx *CC_THISCALL S4R_CAITaskForceMember_SetInfo(game::ai::taskforce::CAITaskForceMember *self, uint32_t kind)
{
    game::ai::entities::CAIEntityInfoEx *info = self->SetInfo(kind);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 here (no tail jump) */
    return info;
}
