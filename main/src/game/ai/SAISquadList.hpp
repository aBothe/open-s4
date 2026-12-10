/* game/ai/SAISquadList.hpp - SAISquadList: a list of up to 30 (id, value, third) entries that the squad tick (0x506F80)
   refreshes. Five of them are inside the player's AI object: at owner+0x108, +0x294, +0x420, +0x5AC and +0x738 (0x18C bytes
   each). Entries are 1-based: entry p is at +0x08 + 12 * p for p = 1 to count (count at +0x04); entry[0] at +0x08 is not
   used. The time of the last refresh is at +0x188. The layout is from the disassembly of 0x50B6A0 (refresh) and 0x50B560
   (remove); the names are guesses from their use. Namespace game::ai. */
#ifndef S4R_SAISQUADLIST_HPP
#define S4R_SAISQUADLIST_HPP

#include "msvc6.h"

namespace game::ai {
struct SAISquadListEntry {
    uint32_t id;      /* +0: the object id (its value is read by 0x508230) */
    uint32_t value;   /* +4: the value stored with the entry; the refresh removes the entry when the id's value differs */
    uint32_t third;   /* +8: a count the squad tick reads (and stores as the table entry's +8 in the first pass) */
};

struct SAISquadList {
    uint32_t             reserved00;      /* +0x00: not read */
    uint32_t             count;           /* +0x04: the entries in use (1 to 30) */
    SAISquadListEntry    entry[31];       /* +0x08: entry[p] at +0x08 + 12 * p (entry[0] is not used) */
    uint8_t              reserved17C[0x0C]; /* +0x17C to +0x187: not read */
    uint32_t             time;            /* +0x188: the game tick of the last refresh (0x50B6A0) */

    /* 0x50B6A0 (thiscall, no argument): drops the entries whose value differs from the id's value now, then sets time */
    void Refresh();
    /* 0x50B560 (thiscall, one argument p = 1-based index): removes entry p by shifting the later entries down */
    void RemoveEntry(uint32_t p);
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::SAISquadList, count) == 0x04, "SAISquadList layout");
static_assert(offsetof(game::ai::SAISquadList, entry) == 0x08, "SAISquadList layout");
static_assert(offsetof(game::ai::SAISquadList, time) == 0x188, "SAISquadList layout");
static_assert(sizeof(game::ai::SAISquadListEntry) == 12, "SAISquadList entry size");
static_assert(sizeof(game::ai::SAISquadList) == 0x18C, "SAISquadList size");
#pragma clang diagnostic pop

/* hook entry points (SAISquadList.cpp) */
void CC_THISCALL S4R_SAISquadList_Refresh(game::ai::SAISquadList *self);                           /* 0x50B6A0 (ret 0) */
void CC_THISCALL S4R_SAISquadList_RemoveEntry(game::ai::SAISquadList *self, uint32_t p);           /* 0x50B560 (ret 4) */

#endif
