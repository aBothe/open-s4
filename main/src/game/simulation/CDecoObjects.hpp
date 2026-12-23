/* game/simulation/CDecoObjects.hpp - the deco object manager at 0x682A38 (CDecoObjects is our name: no RTTI class; a guess from its contents).
   Its first member is the deco objects' block pool (trees, stones, plants, mushrooms, hives and shadow herbs are blocks of it),
   a flag byte at +0x1C that the savegame writes first, and the cell functions the gardener, the mushroom farmer and the
   landscape tick call. The object is not constructed by the rebuild (fixed address), so sizeof is only a lower bound. */
#ifndef S4R_CDECOOBJECTS_HPP
#define S4R_CDECOOBJECTS_HPP

#include "s4.h"
#include "msvc6.h"
#include "util/BlockPool.hpp"

namespace game::simulation {

class CDecoObjects {
public:
    static CDecoObjects &Instance() { return GAME_VAR(CDecoObjects, 0x00682A38); } /* the object at 0x682A38 */

    /* +0x00: the deco objects' block pool */
    util::BlockPool pool;
    uint8_t pad18[4];
    uint8_t flag1C;                  /* +0x1C: a bool the savegame writes first (SaveDecoObjects); not read by the rebuilt code */

    /* 0x40DCD0 (cdecl, one argument: the size; ret 0): a block of the pool (util::BlockPool::AllocBlock) */
    static void *AllocBlock(int size) { return Instance().pool.AllocBlock(size); }
    /* 0x40DD40 (cdecl, one argument: the block; ret 0): the block goes back to the pool (util::BlockPool::FreeBlock) */
    static void FreeBlock(void *block) { Instance().pool.FreeBlock(block); }
    /* 0x40EA50 (stdcall, one argument, ret 4): deletes the object of the id when it is a deco object (kind ObjectKind::DecoObject,
       0x20). Id 0, an empty slot and the other kinds are left alone. The deletion is CObjectList::Delete on the manager at 0xA32A2C. */
    static void DeleteCellObject(int id);

    /* 0x40E100 (thiscall, no arguments; ret 0): zeroes the 0x2583 dwords from +0x20 (the cell arrays of this manager; rep stosd).
       CLogic::DtorBody calls it as the destructor body of the object at 0x682A38. */
    void ClearCells();

    /* 0x40EA10 (thiscall, one argument: the id; ret 4): removes the deco object of the id. For an id other than 0 the object's
       position (x: the low word, y: the high word, signed) and its word0C go to 0x40ECA0 (thiscall on this, with 0 as the last
       argument; that routine reads ecx through 0x40EAE0, so this is passed on), then CObjectList::Delete removes the object. There
       is no check of the table entry, as in the original. The callers pass the manager as this. */
    void RemoveObject(int id);

    /* The cell functions, still the original (names are guesses from the callers): */
    /* 0x40FC10 (thiscall, four arguments: x, y, the object's word0C and its slot-10 answer; ret 0x10): the cell marks of a deco object at (x, y) */
    void SetCellMarks(int x, int y, int word0C, int slot10Answer)
    {
        reinterpret_cast<void (CC_THISCALL *)(CDecoObjects *, int, int, int, int)>(0x0040FC10)(this, x, y, word0C, slot10Answer);
    }
    /* 0x40FCC0 (thiscall, two arguments: the cell index and a second value, 0 in the landscape tick; ret 8): the tick's work on a cell */
    void UpdateCell(int cell, int arg)
    {
        reinterpret_cast<void (CC_THISCALL *)(CDecoObjects *, int, int)>(0x0040FCC0)(this, cell, arg);
    }
    /* 0x40E9A0 (thiscall, five arguments: x, y, the old value and two zeros; ret 0x14): the mushroom farmer's removal at (x, y) */
    int RemoveAt(int x, int y, uint32_t old, int arg4, int arg5)
    {
        return reinterpret_cast<int (CC_THISCALL *)(CDecoObjects *, int, int, uint32_t, int, int)>(0x0040E9A0)(this, x, y, old, arg4, arg5);
    }

    /* 0x40E8D0 (thiscall, five arguments x, y, value, a4, a5; ret 0x14; not virtual): 0x40EFD0 (x, y, value, a4, a5, 0, 0; ret 0x1C)
       and then 0x40EB20 (x, y, value, 0; ret 0x10) run; returns the eax of 0x40EFD0 (CDecoObjects.cpp) */
    uint32_t MarkCell(int x, int y, int value, int a4, int a5);
};

static_assert(offsetof(CDecoObjects, pool) == 0x00, "pool");
static_assert(offsetof(CDecoObjects, flag1C) == 0x1C, "flag1C");

}

/* the hook entries (cdecl) */
void CC_CDECL S4R_CDecoObjects_FreeBlock(void *block);
void *CC_CDECL S4R_CDecoObjects_AllocBlock(int size);
void CC_THISCALL S4R_CDecoObjects_ClearCells(game::simulation::CDecoObjects *self); /* 0x40E100 */
void CC_THISCALL S4R_CDecoObjects_RemoveObject(game::simulation::CDecoObjects *self, int id); /* 0x40EA10 (thiscall, ret 4) */
void CC_STDCALL S4R_CDecoObjects_DeleteCellObject(int id); /* 0x40EA50 (ret 4) */
uint32_t CC_THISCALL S4R_CDecoObjects_MarkCell(game::simulation::CDecoObjects *self, int x, int y, int value, int a4, int a5); /* 0x40E8D0 (ret 0x14) */

#endif
