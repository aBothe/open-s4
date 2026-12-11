/*
 * game/movement/astar/CAStar64Worker.cpp - the Worker class of the window path search (see CAStar64Worker.hpp).
 */
#include "s4.h"
#include "game/movement/astar/CAStar64Worker.hpp"

namespace game::movement {

/* the record table of the values (20 bytes per entry, the value in the high word of the first dword) */
static uint32_t RecordFirstDword(unsigned value)
{
    return *reinterpret_cast<const uint32_t *>(0x009040FC + value * 20);
}

/* the class word of each cell of the window (0x681DFC, one word per window cell) */
static uint16_t *WorkerCellClass()
{
    return *reinterpret_cast<uint16_t **>(0x00681DFC);
}

/* the class word of each cell of the map (0x9A4124, one word per cell) */
static uint16_t *MapCellClass()
{
    return *reinterpret_cast<uint16_t **>(0x009A4124);
}

/* 0x5186E0 (cdecl, no arguments): the object at 0x81FDF0 gets this class's vtable */
void CAStar64Worker::Construct()
{
    new (reinterpret_cast<void *>(0x0081FDF0)) CAStar64Worker();
}

/* 0x519D50 (thiscall, no arguments; ret 0): the callbacks, then the class value of the start cell's window cell */
bool CAStar64Worker::Setup()
{
    Passable() = &CAStar64Worker::CellPassable;
    Cost() = &CAStar64Worker::CellCost;
    unsigned start = StartCell();
    int row = static_cast<int>(start >> 7);
    int col = static_cast<int>(start & 0x3F);
    int index = WindowBase() + row * MapWidth() + col;
    uint16_t value = WorkerCellClass()[index];
    uint32_t first = RecordFirstDword(value);
    ClassValue() = first >> 16;
    return (first >> 16) != 0;
}

/* 0x519DB0 (fastcall, cell in ecx; ret 0): the cell's class word is at least 10, and its record has the class value */
int CAStar64Worker::CellPassable(unsigned cell)
{
    uint32_t word = MapCellClass()[cell];
    if (word < 0xA)
        return 0;
    return (RecordFirstDword(word) >> 16) == ClassValue();
}

/* 0x519DE0 (fastcall, cell in ecx, dir in edx; ret 0): the step cost with the level bits masked by 7 */
int CAStar64Worker::CellCost(unsigned cell, unsigned dir)
{
    return StepCost(cell, dir, 7, 0);
}

}

void CC_CDECL S4R_CAStar64Worker_Construct() { game::movement::CAStar64Worker::Construct(); }
bool CC_THISCALL S4R_CAStar64Worker_Setup(game::movement::CAStar64Worker *self) { return self->CAStar64Worker::Setup(); }
int CC_FASTCALL S4R_CAStar64Worker_CellPassable(unsigned cell) { return game::movement::CAStar64Worker::CellPassable(cell); }
int CC_FASTCALL S4R_CAStar64Worker_CellCost(unsigned cell, unsigned dir) { return game::movement::CAStar64Worker::CellCost(cell, dir); }
