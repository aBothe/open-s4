/**
 * @file CAITaskForceSquad.cpp
 * @brief CAITaskForceSquad (namespace game::ai::taskforce): the member counters by kind
 * @details
 *   slot 4 (0x5164E0): the counter of a kind 2..5, else -1; slot 6 (0x5165B0): RemoveChild, then the counter of the
 *   member's kind goes down when the member was removed; slot 7 (0x516630): ClearChildren, then the four counters are 0.
 *   slot 5 (0x516530): AddChild, then the counter of the member's kind goes up when it was linked. Slot 8 and up stay original.
 */

/* game/ai/taskforce/CAITaskForceSquad.cpp - the squad task force's counters and member removal */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForceSquad.hpp"
#include "game/ai/AIObjectTable.hpp"

namespace game::ai::taskforce {

/* 0x5164E0 (thiscall, one argument, ret 4): the counter of the kind (kind 2 is +0x60), -1 for another kind */
int32_t CAITaskForceSquad::KindCount(int32_t kind)
{
    uint32_t k = static_cast<uint32_t>(kind) - AI_TF_SQUAD_KIND_FIRST;
    if (k >= AI_TF_SQUAD_KIND_COUNT)
        return -1;
    return kindCount[k];
}

/* 0x516530 (thiscall, two stack arguments, ret 8): the base add (0x5147B0); a member that was linked (3) raises
   the counter of its kind (the kind is 2..5; another kind is not counted) */
uint32_t CAITaskForceSquad::AddMember(uint8_t *member, uint32_t mode)
{
    uint32_t result = CAITaskForce::AddChild(member, mode);
    if (result == 3) {
        uint32_t kind = game::ai::ObjectKindNibble(*reinterpret_cast<const uint16_t *>(member));
        uint32_t k = kind - AI_TF_SQUAD_KIND_FIRST;
        if (k < AI_TF_SQUAD_KIND_COUNT)
            kindCount[k]++;
    }
    return result;
}

/* 0x5165B0 (thiscall, one argument, ret 4): the member leaves; its kind's counter goes down when it was removed */
uint32_t CAITaskForceSquad::RemoveMember(uint8_t *member)
{
    uint32_t result = RemoveChild(member);
    if (result == AI_TF_REMOVE_DONE) {
        uint32_t kind = game::ai::ObjectKindNibble(*reinterpret_cast<const uint16_t *>(member));
        uint32_t k = kind - AI_TF_SQUAD_KIND_FIRST;
        if (k < AI_TF_SQUAD_KIND_COUNT)
            kindCount[k]--;
    }
    return result;
}

/* 0x516630 (thiscall, ret 0): the child list is cleared, then the counters */
void CAITaskForceSquad::ClearMembers()
{
    ClearChildren();
    for (int32_t i = 0; i < AI_TF_SQUAD_KIND_COUNT; ++i)
        kindCount[i] = 0;
}

} /* namespace game::ai::taskforce */

int32_t CC_THISCALL S4R_CAITaskForceSquad_KindCount(game::ai::taskforce::CAITaskForceSquad *self, int32_t kind)
{
    return self->KindCount(kind);
}

uint32_t CC_THISCALL S4R_CAITaskForceSquad_AddMember(game::ai::taskforce::CAITaskForceSquad *self, uint8_t *member, uint32_t mode)
{
    return self->AddMember(member, mode);
}

uint32_t CC_THISCALL S4R_CAITaskForceSquad_RemoveMember(game::ai::taskforce::CAITaskForceSquad *self, uint8_t *member)
{
    return self->RemoveMember(member);
}

void CC_THISCALL S4R_CAITaskForceSquad_ClearMembers(game::ai::taskforce::CAITaskForceSquad *self)
{
    self->ClearMembers();
}
