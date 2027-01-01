/**
 * @file SAISquadTable.cpp
 * @brief SAISquadTable
 * @details
 *   `src/game/ai/SAISquadTable.cpp` (with `SAISquadTable.hpp`)
 *   the squad tick's stack table (count, then 48 entries of 20 bytes: id word, flags byte, values a, b, c and a pointer d; the names are guesses): Find (0x50B960), Add (0x50B990, keeps the larger value of each), SetFlag (0x50BA20) and FirstUnflagged (0x50BA50). All four rebuilt; their only callers are the squad tick and each other. Checked: they run in the tick in Romans 1 and Vikings 1: Find and Add on every pass, SetFlag with a registered node (the node count above 0), FirstUnflagged in the order block (Romans 1 twice, Vikings 1 once).
 */

/*
 * SAISquadTable.cpp - SAISquadTable (SAISquadTable.hpp): Find (0x50B960), Add (0x50B990), SetFlag (0x50BA20) and
 * FirstUnflagged (0x50BA50), the helpers of the squad tick (0x506F80, CAIAgentSquads.cpp). All four are rebuilt.
 */
#include "msvc6.h"
#include "game/ai/agents/SAISquadTable.hpp"
#include "game/ai/agents/SAISquadTableEntry.hpp"

using game::ai::agents::SAISquadTable;

/* 0x50B960 (ret 4): the first entry whose id word, zero-extended, equals the argument; -1 when none */
int32_t SAISquadTable::Find(uint32_t id)
{
    for (uint32_t k = 0; k < count; ++k) {
        if (static_cast<uint32_t>(entry[k].id) == id)
            return static_cast<int32_t>(k);
    }
    return -1;
}

/* 0x50B990 (ret 0x10): Add. An entry with the id keeps the larger (signed) of each value. Otherwise, below 48 entries, a
   new entry is appended with the three values, flags 0 and d 0. */
void SAISquadTable::Add(uint32_t id, uint32_t a, uint32_t b, uint32_t c)
{
    int32_t k = Find(id);
    if (k >= 0) {
        SAISquadTableEntry &e = entry[k];
        if (static_cast<int32_t>(e.a) < static_cast<int32_t>(a))
            e.a = a;
        if (static_cast<int32_t>(e.b) < static_cast<int32_t>(b))
            e.b = b;
        if (static_cast<int32_t>(e.c) < static_cast<int32_t>(c))
            e.c = c;
        return;
    }
    if (count >= 0x30)
        return;
    SAISquadTableEntry &n = entry[count];
    n.id = static_cast<uint16_t>(id);
    n.flags = 0;
    n.reserved3 = 0;
    n.a = a;
    n.b = b;
    n.c = c;
    n.d = nullptr;
    ++count;
}

/* 0x50BA20 (ret 8): SetFlag. The entry with the id gets the flag bits ORed into its flags byte; the index (or -1) is the result. */
int32_t SAISquadTable::SetFlag(uint32_t id, uint32_t flag)
{
    int32_t k = Find(id);
    if (k >= 0)
        entry[k].flags |= static_cast<uint8_t>(flag);
    return k;
}

/* 0x50BA50 (ret 4): FirstUnflagged. The first index from start (signed compare with the count) whose flags bit 0 is clear;
   -1 when there is none. */
int32_t SAISquadTable::FirstUnflagged(uint32_t start)
{
    for (int32_t k = static_cast<int32_t>(start); k < static_cast<int32_t>(count); ++k) {
        if ((entry[k].flags & 1) == 0)
            return k;
    }
    return -1;
}

int32_t CC_THISCALL S4R_SAISquadTable_Find(SAISquadTable *self, uint32_t id)
{
    return self->Find(id);
}

void CC_THISCALL S4R_SAISquadTable_Add(SAISquadTable *self, uint32_t id, uint32_t a, uint32_t b, uint32_t c)
{
    self->Add(id, a, b, c);
}

int32_t CC_THISCALL S4R_SAISquadTable_SetFlag(SAISquadTable *self, uint32_t id, uint32_t flag)
{
    return self->SetFlag(id, flag);
}

int32_t CC_THISCALL S4R_SAISquadTable_FirstUnflagged(SAISquadTable *self, uint32_t start)
{
    return self->FirstUnflagged(start);
}
