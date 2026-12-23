/* CWalkingCatapult.cpp - CWalkingCatapult (CWalking.hpp): 0x524F00, its overrides 0x524F40, 0x524F80, 0x524FA0, 0x525040, 0x525070 */
#include "game/map/TileRecord.hpp"
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "game/movement/CWalkingCatapult.hpp"
#include "game/movement/WalkTables.hpp"

/* the two tables only the catapult reads (their owners are not known; the names are by use) */
#define WALK_CATAPULT_CELL_WORD  (game::map::Landscape::Get().PassWords())  /* a word per cell (CellFlagClear) */
#define WALK_CATAPULT_INDEX      (*(uint16_t **)0x009A4128)  /* a walker index per cell (RecordValue, RecordIndex) */

namespace game {
namespace movement {

/* 0x524F00 (fastcall, no argument): the walker of the catapult kind (RTTI CWalkingCatapult, vtable 0x5F9460); kind 3, the int at +0x34 is 0x200 */
CWalking *CWalkingCatapult::Construct(CWalking *self)
{
    return CWalking::Init(self, (void *)0x005F9460, 3, 0x200);
}

/* 0x524F50 (thiscall, one argument): the deleting destructor of CWalkingCatapult (vtable 0x5F9460): the base
   destructor (through the thunk 0x524F70), then free when bit 0 of flags is set */
void *CWalkingCatapult::DeletingDestructor(CWalking *self, int flags)
{
    return self->DeletingDestructor(flags);
}

/* 0x524F40 (thiscall, no argument; slot 15 of the vtable 0x5F9460): the kind of the catapult */
int CWalkingCatapult::Kind()
{
    return 3;
}

/* 0x524F80 (thiscall, one argument; slot 5 of the vtable 0x5F9460): the word minus one, compared unsigned with 0xBFFF:
   1 for a word of 1 to 0xBFFF, 0 for 0 and for 0xC000 and above */
int CWalkingCatapult::CellFlagClear(CWalking *self, int cell)
{
    (void)self;
    uint32_t word = WALK_CATAPULT_CELL_WORD[cell];
    return (word - 1) < 0xBFFF ? 1 : 0;
}

/* 0x524FA0 (thiscall, one argument; slot 6 of the vtable 0x5F9460): the cell and its six neighbours of the 64-wide
   grid are tested in turn (the original's order: cell, +1, +W+1, +W, -1, -W-1, -W, where W is the row width). A cell
   is open when its blocked bit (bit 0 of (game::map::Landscape::Get().CellFlags())) is clear and its cost word (Landscape::CellWords) is not 0.
   The first open cell gives 0 (the original's jump to 0x525034); when none is open the result is 1. The result does
   not depend on the order. Indexes wrap at 32 bits as the original's address arithmetic does. */
int CWalkingCatapult::CellClosed(CWalking *self, int cell)
{
    (void)self;
    uint32_t c = (uint32_t)cell;
    uint32_t w = (uint32_t)game::map::Landscape::Get().Size();
    uint32_t cells[7] = { c, c + 1, c + w + 1, c + w, c - 1, c - w - 1, c - w };
    for (int i = 0; i < 7; i++) {
        uint32_t x = cells[i];
        if (!((game::map::Landscape::Get().CellFlags())[x] & 1) && ::game::map::Landscape::Get().CellWords()[x] != 0)
            return 0;
    }
    return 1;
}

/* 0x525040 (thiscall, one argument; slot 7 of the vtable 0x5F9460): the index of the cell from 0x9A4128, zero when the
   word is 0x8000 or more; the record's sector */
int CWalkingCatapult::RecordValue(CWalking *self, int index)
{
    (void)self;
    uint32_t rec = RecordIndex(self, index);
    return ::game::map::TileRecord::At(rec).Sector();
}

/* 0x525070 (thiscall, one argument; slot 16 of the vtable 0x5F9460): the index word of the argument from 0x9A4128, or 0
   when it is 0x8000 or more */
int CWalkingCatapult::RecordIndex(CWalking *self, int index)
{
    (void)self;
    uint32_t word = WALK_CATAPULT_INDEX[index];
    return word >= 0x8000 ? 0 : (int)word;
}

}
}

CC_FASTCALL game::movement::CWalking *S4R_CWalkingCatapult_Construct(game::movement::CWalking *self)
{
    return game::movement::CWalkingCatapult::Construct(self);
}

CC_THISCALL void *S4R_CWalkingCatapult_DeletingDestructor(game::movement::CWalking *self, int flags)
{
    return game::movement::CWalkingCatapult::DeletingDestructor(self, flags);
}

CC_THISCALL int S4R_CWalkingCatapult_Kind(game::movement::CWalking *self)
{
    (void)self;
    return game::movement::CWalkingCatapult::Kind();
}

CC_THISCALL int S4R_CWalkingCatapult_CellFlagClear(game::movement::CWalking *self, int cell)
{
    return game::movement::CWalkingCatapult::CellFlagClear(self, cell);
}

CC_THISCALL int S4R_CWalkingCatapult_CellClosed(game::movement::CWalking *self, int cell)
{
    return game::movement::CWalkingCatapult::CellClosed(self, cell);
}

CC_THISCALL int S4R_CWalkingCatapult_RecordValue(game::movement::CWalking *self, int index)
{
    return game::movement::CWalkingCatapult::RecordValue(self, index);
}

CC_THISCALL int S4R_CWalkingCatapult_RecordIndex(game::movement::CWalking *self, int index)
{
    return game::movement::CWalkingCatapult::RecordIndex(self, index);
}
