/**
 * @file SAISquadList.cpp
 * @brief SAISquadList
 * @details
 *   `src/game/ai/SAISquadList.cpp` (with `SAISquadList.hpp`)
 *   the squad tick's value lists (0x18C bytes, five in the player's AI object at owner+0x108, +0x294, +0x420, +0x5AC, +0x738; 30 entries of id, value and a third; the time at +0x188; the layout and the names are guesses from the disassembly). Rebuilt: Refresh (0x50B6A0: entries whose value differs from 0x508230 are removed, then the time) and RemoveEntry (0x50B560). Checked: Refresh runs on every tick (Romans 1 and Vikings 1, see the CAIAgentSquads row). RemoveEntry was not instrumented: whether a removal happened in these runs is not known.
 */

/*
 * SAISquadList.cpp - SAISquadList (SAISquadList.hpp): Refresh (0x50B6A0) and RemoveEntry (0x50B560), the helpers of the
 * squad tick (0x506F80, CAIAgentSquads.cpp). Both are rebuilt; the object table value 0x508230 stays original.
 */
#include "s4.h"
#include "game/ai/AIConstants.hpp"
#include "game/ai/agents/SAISquadList.hpp"

using game::ai::agents::SAISquadList;

/* the original's function called here (cdecl; the id is pushed) */
#define FUN_00508230_Value ((int32_t (CC_CDECL *)(uint32_t id))0x00508230)

/* 0x50B6A0 (ret 0, thiscall): Refresh. An empty list only takes the time. Otherwise each entry p from 1 is compared with the
   value of its id (0x508230): an entry whose stored value differs is removed (RemoveEntry, the next entry moves to p), the
   others are kept. Then the time is the game tick. */
void SAISquadList::Refresh()
{
    if (count < 1) {
        time = AI_GAME_TICK;
        return;
    }
    uint32_t p = 1;
    while (p <= count) {
        if (entry[p].value == static_cast<uint32_t>(FUN_00508230_Value(entry[p].id)))
            ++p;
        else
            RemoveEntry(p);
    }
    time = AI_GAME_TICK;
}

/* 0x50B560 (ret 4, thiscall, one argument p, 1-based): RemoveEntry. When p is below the count, the entries p + 1 to count
   move down by one; then the count drops by one (also when p is at or past the count). */
void SAISquadList::RemoveEntry(uint32_t p)
{
    if (p < count) {
        for (uint32_t k = p; k < count; ++k)
            entry[k] = entry[k + 1];
    }
    --count;
}

void CC_THISCALL S4R_SAISquadList_Refresh(SAISquadList *self)
{
    self->Refresh();
}

void CC_THISCALL S4R_SAISquadList_RemoveEntry(SAISquadList *self, uint32_t p)
{
    self->RemoveEntry(p);
}
