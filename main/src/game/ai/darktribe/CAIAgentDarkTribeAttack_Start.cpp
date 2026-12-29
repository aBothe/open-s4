/**
 * @file CAIAgentDarkTribeAttack_Start.cpp
 * @brief CAIAgentDarkTribeAttack::StartAttack (0x5023F0): the attack's start, a helper of the attack's tick.
 * @details
 *   Thiscall on the attack agent, two stack arguments (mode, flag), ret 8. Returns 1 when the attack starts, else 0.
 *   The owner's bucket 7 (owner + 0x5C, the iterator of SAIOwnerIterator) is walked:
 *   - flag not zero: the node is the last one of subtype 12 whose flags have 0x20000000;
 *   - flag zero: the node of subtype 12 with the largest value (its child count, plus 10 when its partner has children and
 *     the count is above zero; the first strict maximum, above zero) is taken.
 *   No node gives 0. The node's first member position (FirstMemberPosition) gives x and y; the owner's player, the position
 *   and mode go to the nearest flying object (0x5087A0, the FlyingEntityBuckets search with the mask 2 or 0 by mode). Zero gives 0.
 *   With flag not zero, that object's record (AttachRecord) must have its holder in state 10 and the node must have 0x20000000
 *   (the link flag); with flag zero the link is always taken. The object of the id (FlyingEntityOfId) must not have flag 1
 *   of its flags word (+0x50), and the link flag must hold, else 0. Then the node gets the order (vtable slot 8, (10, id, 0));
 *   its partner, when there is one, gets the same order, is set to the subtype 7, and when its child count is above the
 *   limit at 0x7D2828, the excess members are removed from the front of the child list (RemoveCandidate). Returns 1.
 *   Callers: SetCandidate (mode 1, flag 0), the tick (mode 0, flag 1) and the check 0x502840 (Check, rebuilt, reads the result).
 *   The EH frame of the original is not kept (none is needed: the body only calls the rebuilt members).
 */

#include "game/ai/config/CAIConfigInt.hpp"
#include "s4.h"
#include "game/ai/darktribe/CAIAgentDarkTribeAttack.hpp"
#include "game/ai/sectors/CAIDarkTribeSectorAI.hpp"
#include "game/ai/SAIOwnerIterator.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/taskforce/CAITaskForceMember.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/objects/IFlyingEntity.hpp"
#include "game/simulation/ObjectIds.hpp"
#include "game/simulation/FlyingEntityBuckets.hpp"

namespace {

/* the virtual slot 8 of a task force (the order): called through the vtable, thiscall, three arguments (ret 0xC), as the original */
uint32_t CallOrderSlot(game::ai::taskforce::CAITaskForce *node, uint32_t a, uint32_t b, uint32_t c)
{
    void **const vtable = *reinterpret_cast<void ***>(node);
    return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t)>(vtable[8])(node, a, b, c);
}

/* the child count above which a partner sheds its excess members (0x7D2828; the name is a guess from its use) */
int32_t PartnerChildLimit() { return ::game::ai::config::CAIConfigInt::DTMaxSoldiersPerTaskForceVar().m_value; }

} /* namespace */

namespace game::ai::darktribe {

/* 0x5087A0 (cdecl, four stack arguments: player, x, y, mode; ret 0; eax is the result). The FlyingEntityBuckets of the global at
   0x732BC0 is searched with owner = player, sub 1, the position (x, y) and the mask 2 when the low byte of mode is not zero, else 0.
   The original's frame has no EH. */
uint32_t CAIAgentDarkTribeAttack::NearestFlyingObject(uint32_t player, uint32_t x, uint32_t y, uint32_t mode)
{
    const unsigned mask = (static_cast<uint8_t>(mode) != 0) ? 2u : 0u;
    return static_cast<uint32_t>(game::simulation::FlyingEntityBuckets::Instance()
        .FindNearest(static_cast<int>(player), 1, static_cast<int>(x), static_cast<int>(y), mask));
}

/* 0x5023F0 (thiscall, two stack arguments: mode, flag; ret 8). See the file comment. */
uint32_t CAIAgentDarkTribeAttack::StartAttack(uint32_t mode, uint32_t flag)
{
    sectors::CAIDarkTribeSectorAI *const ownerSector = this->owner;
    const uint32_t bucketSevenIndex = 7;   /* the owner's bucket 7 (the attack's nodes) */
    SAIOwnerIterator it;
    it.Begin(&ownerSector->group, bucketSevenIndex);

    taskforce::CAITaskForce *chosen = nullptr;
    if (flag != 0) {
        while (it.Next()) {
            taskforce::CAITaskForce *node = it.cur;
            if (node->subtype == 12 && (node->flags & 0x20000000u) != 0)
                chosen = node;
        }
    } else {
        int32_t bestValue = 0;
        while (it.Next()) {
            taskforce::CAITaskForce *node = it.cur;
            if (node->subtype != 12)
                continue;
            int32_t value = node->childCount;
            if (value > 0) {
                const taskforce::CAITaskForce *link = node->partner;
                if (link != nullptr && link->childCount > 0)
                    value += 10;
            }
            if (value > bestValue) {
                bestValue = value;
                chosen = node;
            }
        }
    }
    if (chosen == nullptr)
        return 0;

    uint32_t x = 0;
    int32_t y = 0;
    if (!chosen->FirstMemberPosition(&x, &y))
        return 0;

    const uint32_t player = ownerSector->PlayerIndex();
    const uint32_t id = NearestFlyingObject(player, x, static_cast<uint32_t>(y), mode);
    if (id == 0)
        return 0;

    bool link = (flag == 0);
    if (flag != 0) {
        const taskforce::CAITaskForceMember *record = game::ai::AttachRecord(id, 0);
        const taskforce::CAITaskForce *holder = record->owner;
        link = holder->state == 10 && (chosen->flags & 0x20000000u) != 0;
    }

    game::simulation::ObjectBase *const force = game::simulation::FlyingEntityOfId(static_cast<int>(id));
    if ((reinterpret_cast<const game::simulation::IFlyingEntity *>(force)->flags & 1u) != 0)
        return 0;
    if (!link)
        return 0;

    CallOrderSlot(chosen, 10, id, 0);
    taskforce::CAITaskForce *partner = chosen->partner;
    if (partner == nullptr)
        return 1;

    CallOrderSlot(partner, 10, id, 0);
    partner->SetSubtype(7);
    const int32_t childLimit = PartnerChildLimit();
    if (partner->childCount > childLimit) {
        int32_t excess = partner->childCount - childLimit;
        taskforce::CAITaskForceMember *member = partner->childHead;
        while (member != nullptr && excess > 0) {
            taskforce::CAITaskForceMember *next = member->next;
            partner->RemoveCandidate(member->id);
            --excess;
            member = next;
        }
    }
    return 1;
}

} /* namespace game::ai::darktribe */

/* 0x5023F0: thunk to CAIAgentDarkTribeAttack::StartAttack (thiscall, two stack arguments, ret 8) */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_StartAttack(game::ai::darktribe::CAIAgentDarkTribeAttack *self, uint32_t mode, uint32_t flag)
{
    const uint32_t result = self->StartAttack(mode, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5087A0: thunk to CAIAgentDarkTribeAttack::NearestFlyingObject (cdecl, four stack arguments, ret 0) */
uint32_t CC_CDECL S4R_CAIAgentDarkTribeAttack_NearestFlyingObject(uint32_t player, uint32_t x, uint32_t y, uint32_t mode)
{
    const uint32_t result = game::ai::darktribe::CAIAgentDarkTribeAttack::NearestFlyingObject(player, x, y, mode);
    S4R_NO_TAIL_JUMP();
    return result;
}
