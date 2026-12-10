/* game/ai/SAISquadTable.hpp - SAISquadTable: the table the squad tick (0x506F80) builds on its stack for each pass: a
   count at +0x00 and up to 48 entries of 20 bytes from +0x04 (entry k at +0x04 + 20 * k, k from 0). An entry holds the
   object id (word), a flags byte (bit 0: set by SetFlag; bit 1: set by the tick when it gives an order), three values
   a, b, c and a pointer d (the node or object the tick stores). The layout is from the disassembly of 0x50B960 (Find),
   0x50B990 (Add), 0x50BA20 (SetFlag) and 0x50BA50 (FirstUnflagged); the names are guesses from their use.
   Namespace game::ai. */
#ifndef S4R_SAISQUADTABLE_HPP
#define S4R_SAISQUADTABLE_HPP

#include "msvc6.h"

namespace game::ai {
struct SAISquadTableEntry {
    uint16_t id;          /* +0: the object id (a word) */
    uint8_t  flags;       /* +2: bit 0 set by SetFlag (the table lookup of a node); bit 1 set by the tick for an order */
    uint8_t  reserved3;   /* +3 */
    uint32_t a;           /* +4: the first value (Add's second argument, kept as the larger of the two) */
    uint32_t b;           /* +8: the second value (Add's third argument) */
    uint32_t c;           /* +0xC: the third value (Add's fourth argument) */
    void    *d;           /* +0x10: the node or object the tick stores for the entry */
};

struct SAISquadTable {
    uint32_t             count;          /* +0x00: the entries in use (at most 48) */
    SAISquadTableEntry   entry[48];      /* +0x04: entry k at +0x04 + 20 * k */

    /* 0x50B960 (thiscall, one argument): the index of the entry with this id (the word compared with the full argument), or -1 */
    int32_t Find(uint32_t id);
    /* 0x50B990 (thiscall, four arguments, ret 0x10): the entry with the id gets the larger of each value; else a new entry
       is added when there is room (below 48), with flags 0 and d 0 */
    void Add(uint32_t id, uint32_t a, uint32_t b, uint32_t c);
    /* 0x50BA20 (thiscall, two arguments, ret 8): ORs the flag byte into the entry with this id; returns the index or -1 */
    int32_t SetFlag(uint32_t id, uint32_t flag);
    /* 0x50BA50 (thiscall, one argument, ret 4): the first index from start with bit 0 of the flags clear, or -1 */
    int32_t FirstUnflagged(uint32_t start);
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::SAISquadTable, entry) == 0x04, "SAISquadTable layout");
static_assert(sizeof(game::ai::SAISquadTableEntry) == 20, "SAISquadTable entry size");
static_assert(offsetof(game::ai::SAISquadTableEntry, flags) == 0x02, "SAISquadTable layout");
static_assert(offsetof(game::ai::SAISquadTableEntry, d) == 0x10, "SAISquadTable layout");
static_assert(sizeof(game::ai::SAISquadTable) == 4 + 48 * 20, "SAISquadTable size");
#pragma clang diagnostic pop

/* hook entry points (SAISquadTable.cpp) */
int32_t CC_THISCALL S4R_SAISquadTable_Find(game::ai::SAISquadTable *self, uint32_t id);                                  /* 0x50B960 (ret 4) */
void CC_THISCALL S4R_SAISquadTable_Add(game::ai::SAISquadTable *self, uint32_t id, uint32_t a, uint32_t b, uint32_t c);  /* 0x50B990 (ret 0x10) */
int32_t CC_THISCALL S4R_SAISquadTable_SetFlag(game::ai::SAISquadTable *self, uint32_t id, uint32_t flag);               /* 0x50BA20 (ret 8) */
int32_t CC_THISCALL S4R_SAISquadTable_FirstUnflagged(game::ai::SAISquadTable *self, uint32_t start);                     /* 0x50BA50 (ret 4) */

#endif
