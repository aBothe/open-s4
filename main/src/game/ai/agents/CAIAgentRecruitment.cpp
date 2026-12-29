/**
 * @file CAIAgentRecruitment.cpp
 * @brief CAIAgentRecruitment (namespace game::ai)
 * @details
 *   the deleting destructor 0x5066C0 and the body 0x5066E0 (jump to the base body 0x5030F0).
 *   The constructor (0x5066A0) is original. The tick (slot 1, 0x5066F0) is rebuilt: the candidate count 0x508AF0, the game LCG at 0x7D894C, the predicate 0x5089C0, the next candidate 0x5089A0, the posts 0x5096E0 and a switch on the player value at +0x10.
 */

/*
 * CAIAgentRecruitment.cpp - CAIAgentRecruitment (CAIAgentRecruitment.hpp), the recruitment agent (vtable 0x5F5D88). Rebuilt:
 * the deleting destructor (0x5066C0) and the body (0x5066E0). The constructor and the tick are original.
 */
#include "s4.h"
#include "game/buildings/CBuildingLists.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIAgentRecruitment.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/CAIMain.hpp"

using game::ai::agents::CAIAgentRecruitment;

#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "game/ai/CAIPlayerSlotTable.hpp"

namespace game::ai::agents {
/* 0x5066E0 (ret 0): the body. The original jumps to the base body (0x5030F0). */
CAIAgentRecruitment::~CAIAgentRecruitment()
{
}

/* 0x5066C0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */

#define AI_RECRUITMENT_NAME          ("recruitment")   /* 'recruitment' */

/* 0x5066A0 (ret 0): the constructor (thiscall, no arguments; returns this in eax). The base constructor (0x5030A0) is called
   with the name 'recruitment' first; then this class's vtable, the owner and the field at +0x28 are stored. Init is not called. */
CAIAgentRecruitment::CAIAgentRecruitment() : CAIAgent(AI_RECRUITMENT_NAME)
{
    this->owner = nullptr;
    this->field28 = 0;
}
} /* namespace game::ai::agents */


/* ---- the tick (slot 1, 0x5066F0) ----
   Boundary (original, called as they are): 0x508AF0 (count of candidates for the owner's record at esi, with 0x18),
   0x5089C0 (predicate on a candidate and the owner's field at +0x104), 0x5089A0 (next candidate), 0x5096E0 (posts an event
   for the candidate: its arguments are the player value at +0xC, the candidate, a code and a count). */

namespace {

/* the record of the player kind table: 95 dwords per entry, indexed by the player's value at +0xC (0x805F48) */
uint32_t PlayerKindTable(uint32_t index)
{
    return *reinterpret_cast<uint32_t *>(reinterpret_cast<uintptr_t>(&game::ai::CAIPlayerSlotTable::Instance()) + index * 380u);
}

} /* namespace */

namespace game::ai::agents {
/* 0x5066F0 (ret 8): slot 1, the tick. Returns 0. The switch on the player's value at +0x10 posts the second group of events;
   the case value 3 posts nothing. */
uint32_t CAIAgentRecruitment::Tick(uint32_t now, uint32_t budget)
{
    (void)now;
    (void)budget;
    uint8_t *player = this->owner->player;
    uint32_t ownerField = this->owner->sectorNumber;
    uint32_t playerValue = *reinterpret_cast<uint32_t *>(player + 0xC);
    uint32_t playerKind = *reinterpret_cast<uint32_t *>(player + 0x10);
    uint32_t mode = PlayerKindTable(playerValue);

    int32_t count = static_cast<int32_t>(game::buildings::CBuildingLists::FirstFor(playerValue, 0x18));

    /* bl is bit 16 of the new seed of the AI's generator */
    bool bl = (AIRandom().Next() & 1) != 0;

    while (count > 0) {
        if (S4R_AIObjectTable_BuildingCellSectorIs(static_cast<uint32_t>(count), ownerField)) {
            CAIMain::SendRecruitEvent(playerValue, count, -1, 0);
            CAIMain::SendRecruitEvent(playerValue, count, 0x1D, 0xC);
            CAIMain::SendRecruitEvent(playerValue, count, 0x20, 0xC);
            CAIMain::SendRecruitEvent(playerValue, count, 0x2C, 0xC);
            if (mode != 1) {
                if (bl) {
                    CAIMain::SendRecruitEvent(playerValue, count, 0x1E, 2);
                    CAIMain::SendRecruitEvent(playerValue, count, 0x21, 8);
                    CAIMain::SendRecruitEvent(playerValue, count, 0x22, 8);
                } else {
                    CAIMain::SendRecruitEvent(playerValue, count, 0x1E, 8);
                    CAIMain::SendRecruitEvent(playerValue, count, 0x1F, 8);
                    CAIMain::SendRecruitEvent(playerValue, count, 0x21, 2);
                }
                switch (playerKind) {
                case 0: /* the owner's count at this+0x28 gates three posts */
                    if (*reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(this) + 0x28) > 0) {
                        CAIMain::SendRecruitEvent(playerValue, count, 0x23, 1);
                        CAIMain::SendRecruitEvent(playerValue, count, 0x24, 1);
                        CAIMain::SendRecruitEvent(playerValue, count, 0x25, 1);
                    }
                    break;
                case 1:
                    CAIMain::SendRecruitEvent(playerValue, count, 0x26, 0xC);
                    CAIMain::SendRecruitEvent(playerValue, count, 0x27, 4);
                    break;
                case 2:
                    CAIMain::SendRecruitEvent(playerValue, count, 0x29, 0xC);
                    CAIMain::SendRecruitEvent(playerValue, count, 0x2A, 4);
                    break;
                case 4:
                    CAIMain::SendRecruitEvent(playerValue, count, 0x3D, 0xC);
                    CAIMain::SendRecruitEvent(playerValue, count, 0x3E, 4);
                    break;
                default:
                    break;
                }
            }
            bl = !bl;
        }
        count = static_cast<int32_t>(S4R_AIObjectTable_BuildingWord2A(count));
    }
    return 0;
}
} /* namespace game::ai::agents */

/* hook entry points: thin thunks to the members */
uint32_t CC_THISCALL S4R_CAIAgentRecruitment_Tick(CAIAgentRecruitment *self, uint32_t now, uint32_t budget) { return self->CAIAgentRecruitment::Tick(now, budget); }

/* hook entry points (thin thunks; the members are called qualified) */
game::ai::agents::CAIAgentRecruitment *CC_THISCALL S4R_CAIAgentRecruitment_Ctor(game::ai::agents::CAIAgentRecruitment *self)
{
    return ::new (static_cast<void *>(self)) CAIAgentRecruitment();
}
void CC_THISCALL S4R_CAIAgentRecruitment_DtorBody(game::ai::agents::CAIAgentRecruitment *self)
{
    self->game::ai::agents::CAIAgentRecruitment::~CAIAgentRecruitment();
    S4R_NO_TAIL_JUMP();
}
game::ai::agents::CAIAgentRecruitment *CC_THISCALL S4R_CAIAgentRecruitment_DeletingDtor(game::ai::agents::CAIAgentRecruitment *self, uint32_t flags)
{
    self->game::ai::agents::CAIAgentRecruitment::~CAIAgentRecruitment();
    if (flags & 1)
        game_delete(self);
    return self;
}
