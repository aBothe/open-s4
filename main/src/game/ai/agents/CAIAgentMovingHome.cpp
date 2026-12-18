/**
 * @file CAIAgentMovingHome.cpp
 * @brief CAIAgentMovingHome (namespace game::ai)
 * @details
 *   the deleting destructor 0x512BD0 and the body 0x512BF0 (jump to 0x5030F0). The tick (slot 1, 0x506580) is rebuilt.
 *   The constructor is inline in the owner (0x512650). The tick (slot 1, 0x506580) walks the owner's list at +0xCC for entries of kind 3, compares the chains at +0x14 by cell value, and calls 0x514760 and 0x513E90 at the boundary.
 */

/*
 * CAIAgentMovingHome.cpp - CAIAgentMovingHome (CAIAgentMovingHome.hpp), the moving-home agent (vtable 0x5F739C). Rebuilt:
 * the deleting destructor (0x512BD0) and the body (0x512BF0). The constructor and the tick are original.
 */
#include "s4.h"
#include "game/map/MapPosition.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/agents/CAIAgentMovingHome.hpp"
#include "game/map/CellIndex.hpp"

using game::ai::agents::CAIAgentMovingHome;

namespace game::ai::agents {
/* 0x512BF0 (ret 0): the body. The original jumps to the base body (0x5030F0). */
void CAIAgentMovingHome::DtorBody()
{
    CAIAgent::DtorBody();
}

/* 0x512BD0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentMovingHome *CAIAgentMovingHome::DeletingDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}
} /* namespace game::ai::agents */

/* ---- the tick (slot 1, 0x506580) ----
   The tick is the "go home" check of the owner's groups: an entry (a group of units, kind 3) whose chain of members is not on
   the owner's cell (the owner's position at +0xF8/+0xFC, compared by the cell's high word) is sent home: 0x513E90 sets the
   entry's state to 3 (0x514760), orders its slot 8 to the owner's packed position, and sets the owner's timer. An entry whose
   members are all on the cell gets state 5 (0x514760) and its slot 8 with no position. Slot 5 of the entry is called with the
   first mismatching member. What makes a member leave the cell (the losses, as the owner sees them) is not checked yet.
   Original, the boundary: 0x514760 (the entry's state), 0x513E90 (the owner's send-home notify) and the entry's vtable slots
   2, 5 and 8 (the entry's class is not rebuilt). */
#define FUN_00513E90_OwnerNotify ((void (CC_THISCALL *)(void *owner, void *entry))0x00513E90)

#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"

namespace {

/* a field of the agent or of a member node at a byte offset */
template <typename T>
T &MHField(void *base, uint32_t offset)
{
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(base) + offset);
}

/* the cell index of a packed position (x low word, y high word) on the grid of 0x7D8948 */
game::map::CellIndex PackedCell(game::map::MapPosition packed)
{
    /* whole cells, as the original (0x5065F1..0x506992) reads them: x = low word, y = high word, no shift */
    return game::map::PositionIndex(packed);
}

} /* namespace */

namespace game::ai::agents {
/* 0x506580 (ret 8): slot 1, the tick. Returns 0 after the list walk; with no owner count it returns ((+8) * 5 << 13) | 1. */
uint32_t CAIAgentMovingHome::Tick(uint32_t arg1, uint32_t arg2)
{
    (void)arg1;
    (void)arg2;
    game::ai::sectors::CAINormalSectorAI &owner = *this->owner;
    if (owner.group.subtypeCounts[3] == 0)
        return ((MHField<uint32_t>(this, 8) * 5) << 13) | 1;

    game::ai::taskforce::CAITaskForce *entry = owner.group.lists[2];
    if (entry == nullptr)
        return 0;
    while (entry != nullptr) {
        game::ai::taskforce::CAITaskForce *next = entry->listNext;
        if (entry->subtype == 3) {
            if (static_cast<uint32_t>(entry->childCount) > 0) {
                /* the owner's position (+0xF8 and +0xFC) and the cell's high word */
                const uint32_t ownerPacked = static_cast<uint32_t>(game::map::MapPosition::Pack(owner.posX, owner.posY));
                const uint32_t cellValue = game::ai::MapCellRecordHigh(PackedCell(game::map::MapPosition(static_cast<int>(ownerPacked))));
                /* the members of the task force, from the tail */
                game::ai::taskforce::CAITaskForceMember *node = entry->childTail;
                game::ai::taskforce::CAITaskForceMember *mismatch = nullptr;
                while (node != nullptr) {
                    const uint32_t id = node->id;
                    const uint32_t nodeValue =
                        game::ai::MapCellRecordHigh(PackedCell(game::ai::ObjectPackedPosition(id)));
                    if (nodeValue != cellValue) {
                        mismatch = node;
                        break;
                    }
                    node = node->prev;
                }
                if (mismatch == nullptr) {
                    entry->SetSubtype(5);
                    ((void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))VFUNC(entry, 8))(entry, 0, 0, 0);
                } else {
                    ((void (CC_THISCALL *)(void *, void *, uint32_t))VFUNC(entry, 5))(entry, mismatch, 2);
                    FUN_00513E90_OwnerNotify(&owner, entry);
                }
            } else if (entry != nullptr) {
                ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(entry, 2))(entry, 1);
            }
        }
        entry = next;
    }
    return 0;
}
} /* namespace game::ai::agents */

/* hook entry points: thin thunks to the members */
void CC_THISCALL S4R_CAIAgentMovingHome_DtorBody(CAIAgentMovingHome *self) { self->DtorBody(); }
CAIAgentMovingHome *CC_THISCALL S4R_CAIAgentMovingHome_DeletingDtor(CAIAgentMovingHome *self, uint32_t flags) { return self->DeletingDtor(flags); }
uint32_t CC_THISCALL S4R_CAIAgentMovingHome_Tick(CAIAgentMovingHome *self, uint32_t arg1, uint32_t arg2) { return self->Tick(arg1, arg2); }
