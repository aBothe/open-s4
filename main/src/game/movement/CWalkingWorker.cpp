/* CWalkingWorker.cpp - CWalkingWorker (CWalking.hpp): 0x524E00, its overrides 0x524E40, 0x524E80, 0x524EC0 */
#include "game/map/TileRecord.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/movement/CWalkingWorker.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/map/Landscape.hpp"

namespace game {
namespace movement {

/* 0x524E00 (thiscall, one argument): the walker of the worker kind (RTTI CWalkingWorker, vtable 0x5F9414); kind 0, the int at +0x34 is arg | 0x10 */
CWalkingWorker::CWalkingWorker(int arg) : CWalkingBase(0, arg | 0x10)
{
}

/* 0x524E50 (thiscall, one argument): the deleting destructor of CWalkingWorker (vtable 0x5F9414): the base
   destructor (through the thunk 0x524E70), then free when bit 0 of flags is set */
void *CWalkingWorker::DeletingDestructor(int flags)
{
    this->CWalkingWorker::~CWalkingWorker();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x524E40 (thiscall, no argument; slot 15 of the vtable 0x5F9414): the kind of the worker */
int CWalkingWorker::Kind()
{
    return 1;
}

/* 0x524E80 (thiscall, one argument; slot 5 of the vtable 0x5F9414): the worker's CellFlagClear. The record index of
   the cell (the word at 0x9A4124[cell]) must be 10 or more; the record's owning player then has to be the walker's
   arg nibble (0x5239F0). Less than 10 gives 0 (the original's al = 0 path). */
int CWalkingWorker::CellFlagClear(int cell)
{
    int index = (game::map::Landscape::Get().TerritoryIndex())[cell];
    if (index < 10)
        return 0;
    int nibble = ArgLowNibble();                 /* 0x5239F0: a direct call in the original */
    return ::game::map::TileRecord::At(index).OwningPlayer() == (uint32_t)nibble;
}

/* 0x524EC0 (thiscall, one argument; slot 7 of the vtable 0x5F9414): the worker's RecordValue. The eco sector of the
   record (the base class reads the sector). */
int CWalkingWorker::RecordValue(int index)
{
    uint16_t rec = (game::map::Landscape::Get().TerritoryIndex())[index];
    return ::game::map::TileRecord::At(rec).EcoSector();
}

}
}

CC_THISCALL game::movement::CWalking *S4R_CWalkingWorker_Construct(game::movement::CWalking *self, int arg)
{
    return new (self) game::movement::CWalkingWorker(arg);
}

CC_THISCALL void *S4R_CWalkingWorker_DeletingDestructor(game::movement::CWalking *self, int flags)
{
    return static_cast<game::movement::CWalkingWorker *>(self)->CWalkingWorker::DeletingDestructor(flags);
}

CC_THISCALL int S4R_CWalkingWorker_Kind(game::movement::CWalking *self)
{
    return static_cast<game::movement::CWalkingWorker *>(self)->CWalkingWorker::Kind();
}

CC_THISCALL int S4R_CWalkingWorker_CellFlagClear(game::movement::CWalking *self, int cell)
{
    return static_cast<game::movement::CWalkingWorker *>(self)->CWalkingWorker::CellFlagClear(cell);
}

CC_THISCALL int S4R_CWalkingWorker_RecordValue(game::movement::CWalking *self, int index)
{
    return static_cast<game::movement::CWalkingWorker *>(self)->CWalkingWorker::RecordValue(index);
}
