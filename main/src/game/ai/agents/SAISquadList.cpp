/**
 * @file SAISquadList.cpp
 * @brief SAISquadList
 * @details
 *   `src/game/ai/SAISquadList.cpp` (with `SAISquadList.hpp`)
 *   the squad tick's value lists (0x18C bytes, five in the player's AI object at owner+0x108, +0x294, +0x420, +0x5AC, +0x738; 30 entries of id, value and a third; the time at +0x188; the layout and the names are guesses from the disassembly). Rebuilt: Refresh (0x50B6A0: entries whose value differs from 0x508230 are removed, then the time) and RefreshIfStale (0x50B700). Entries are removed with CAIKeyedRecordList::EraseAt (0x50B560). Checked: Refresh runs on every tick (Romans 1 and Vikings 1, see the CAIAgentSquads row). The removal was not instrumented: whether a removal happened in these runs is not known.
 */

/*
 * SAISquadList.cpp - SAISquadList (SAISquadList.hpp): Refresh (0x50B6A0) and RefreshIfStale (0x50B700), the
 * helpers of the squad tick (0x506F80, CAIAgentSquads.cpp). All are rebuilt; the object table value 0x508230 stays original.
 */
#include "s4.h"
#include "game/ai/CAIMain.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/agents/SAISquadList.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/sectors/CAIKeyedRecordList.hpp"

using game::ai::agents::SAISquadList;

/* the original's function called here (cdecl; the id is pushed) */

/* 0x50B6A0 (ret 0, thiscall): Refresh. An empty list only takes the time. Otherwise each entry p from 1 is compared with the
   value of its id (0x508230): an entry whose stored value differs is removed (0x50B560, CAIKeyedRecordList::EraseAt; the next entry moves to p), the
   others are kept. Then the time is the game tick. */
void SAISquadList::Refresh()
{
    if (count < 1) {
        time = game::ai::CAIMain::GameTick();
        return;
    }
    uint32_t p = 1;
    while (p <= count) {
        if (entry[p].value == static_cast<uint32_t>(static_cast<int32_t>(S4R_AIObjectTable_Dword4(entry[p].id))))
            ++p;
        else
            reinterpret_cast<game::ai::sectors::CAIKeyedRecordList *>(this)->EraseAt(static_cast<int32_t>(p));
    }
    time = game::ai::CAIMain::GameTick();
}

/* 0x50B700 (ret 0, thiscall): RefreshIfStale. When the time is the game tick already, nothing happens; otherwise Refresh runs
   (the original jumps to 0x50B6A0 with the same object). */
void SAISquadList::RefreshIfStale()
{
    if (time != game::ai::CAIMain::GameTick())
        Refresh();
}

void CC_THISCALL S4R_SAISquadList_Refresh(SAISquadList *self)
{
    self->Refresh();
}

void CC_THISCALL S4R_SAISquadList_RefreshIfStale(SAISquadList *self)
{
    self->RefreshIfStale();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

