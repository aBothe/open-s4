/**
 * @file CDecoObjects.cpp
 * @brief CDecoObjects (our name, no RTTI; the deco object manager at 0x682A38): the pool's alloc and free thunks
 * @details
 *   The manager holds the deco objects' `util::BlockPool` first, and a saved flag byte at +0x1C. `AllocBlock` (0x40DCD0, cdecl,
 *   size; ret 0) and `FreeBlock` (0x40DD40, cdecl, block; ret 0) are `util::BlockPool::AllocBlock/FreeBlock` on that pool (the
 *   "Sizes mismatch." check, refill and debug mark; the debug unmark). The scalar deleting destructors of the tree, stone, plant,
 *   mushroom, hive and shadow herb objects call `FreeBlock`.
 *   The cell functions `SetCellMarks` (0x40FC10), `RemoveAt` (0x40E9A0, the mushroom farmer) and `ReadKindRecord` (0x40EAE0) are
 *   ported here; `UpdateCell` (0x40FCC0, the landscape tick) is still called by its address (names are guesses). The gardener, mushroom farmer, landscape
 *   tick and the deco save write read the object only through `CDecoObjects::Instance()`.
 *   Checked: checkrets 0 mismatches; seed traces on Romans 1 and the dark test map identical with the two hooks skipped and with the
 *   baselines (`AllocBlock` ran 239 times on Romans 1); a random map exits normally. Not reached: `FreeBlock`, the three cell
 *   functions' call sites and the deco save.
 */

#include "game/simulation/CDecoObjects.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/map/Landscape.hpp"

void CC_CDECL S4R_CDecoObjects_FreeBlock(void *block) { game::simulation::CDecoObjects::FreeBlock(block); }
void *CC_CDECL S4R_CDecoObjects_AllocBlock(int size) { return game::simulation::CDecoObjects::AllocBlock(size); }
/* 0x4116E0: a second copy of 0x40DCD0 (the same code on the same pool), so the same member serves */
void *CC_CDECL S4R_CDecoObjects_AllocBlock_4116E0(int size) { return game::simulation::CDecoObjects::AllocBlock(size); }

/* 0x40EA50 (stdcall, one argument, ret 4): deletes the object of the id when it is a deco object (0x20); id 0 and empty or other
   slots are left alone. The table read is CObjectList::Instance()[id]; the deletion runs on the manager at 0xA32A2C. */
void game::simulation::CDecoObjects::DeleteCellObject(int id)
{
    if (id == 0)
        return;
    game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
    if (obj == nullptr || obj->kind != game::simulation::ObjectKind::DecoObject)
        return;
    /* CObjectList::Delete does not read its `this` in the original (0x4763F0 uses CObjectList); calling it on the
       manager at 0xA32A2C made the member read the table from the manager's memory: an access violation (0xC0000005) on a
       garbage pointer, seen with the id 0x2BC in S4Rebuild.log */
    game::simulation::CObjectList::Instance().Delete(id);
}

void CC_STDCALL S4R_CDecoObjects_DeleteCellObject(int id)
{
    game::simulation::CDecoObjects::DeleteCellObject(id);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

namespace {
/* the count of dwords that 0x40E100 zeroes (rep stosd with ecx = 0x2583) */
constexpr unsigned kClearedCellDwords = 0x2583;
}

/* 0x40E100 (thiscall, no arguments; ret 0): the cell arrays from +0x20 are zeroed */
void game::simulation::CDecoObjects::ClearCells()
{
    uint32_t *cells = reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x20);
    for (unsigned i = 0; i < kClearedCellDwords; ++i)
        cells[i] = 0;
}

void CC_THISCALL S4R_CDecoObjects_ClearCells(game::simulation::CDecoObjects *self)
{
    self->ClearCells();
    S4R_NO_TAIL_JUMP();
}

/* 0x40E8D0 (thiscall on this, five arguments x, y, value, a4, a5; ret 0x14; not virtual). Two calls, both not rebuilt and both
   on this (ecx): first 0x40EFD0 with the five arguments and two zeros (seven stack arguments, ret 0x1C; it uses a C++ EH frame,
   which is not in this code), then 0x40EB20 with (x, y, value, 0) (ret 0x10). The result is the eax of the first call: the
   original stores it in the fifth argument's slot and reads it back after the second call. */
uint32_t game::simulation::CDecoObjects::MarkCell(int x, int y, int value, int a4, int a5)
{
    /* 0x0040EFD0 (thiscall, seven stack arguments: x, y, value, a4, a5, 0, 0; ret 0x1C; not rebuilt) */
    const uint32_t result = reinterpret_cast<uint32_t (CC_THISCALL *)(CDecoObjects *, int, int, int, int, int, int, int)>(0x0040EFD0)(
        this, x, y, value, a4, a5, 0, 0);
    /* 0x0040EB20 (thiscall, four stack arguments: x, y, value, 0; ret 0x10; not rebuilt) */
    reinterpret_cast<void (CC_THISCALL *)(CDecoObjects *, int, int, int, int)>(0x0040EB20)(this, x, y, value, 0);
    return result;
}

uint32_t CC_THISCALL S4R_CDecoObjects_MarkCell(game::simulation::CDecoObjects *self, int x, int y, int value, int a4, int a5)
{
    uint32_t result = self->MarkCell(x, y, value, a4, a5);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x40EA10 (thiscall, one argument: the id; ret 4): see the header. The original reads the table entry and its position and word0C
   before the call, and passes its ecx (this) on to 0x40ECA0 without writing it first; the deletion gets the global object list. */
void game::simulation::CDecoObjects::RemoveObject(int id)
{
    if (id == 0)
        return;
    game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[static_cast<unsigned>(id)];
    const int x = obj->pos.X();
    const int y = obj->pos.Y();
    const int word0C = obj->type;
    /* 0x40ECA0 (thiscall, four arguments: x, y, word0C, a zero; ret 0x10): not rebuilt */
    reinterpret_cast<void (CC_THISCALL *)(CDecoObjects *, int, int, int, int)>(0x0040ECA0)(this, x, y, word0C, 0);
    game::simulation::CObjectList::Instance().Delete(id);
}

void CC_THISCALL S4R_CDecoObjects_RemoveObject(game::simulation::CDecoObjects *self, int id)
{
    self->RemoveObject(id);
    S4R_NO_TAIL_JUMP();
}

/* 0x40E9A0 (thiscall, five arguments: x, y, old, arg4, arg5; ret 0x14): calls 0x40EFD0 (thiscall, x, y, old, arg4, arg5, 0, 0;
   ret 0x1C, not rebuilt; it has a C++ EH frame, which is not in this code) and returns its eax. */
int game::simulation::CDecoObjects::RemoveAt(int x, int y, uint32_t old, int arg4, int arg5)
{
    return reinterpret_cast<int (CC_THISCALL *)(CDecoObjects *, int, int, uint32_t, int, int, int, int)>(0x0040EFD0)(
        this, x, y, old, arg4, arg5, 0, 0);
}

int32_t CC_THISCALL S4R_CDecoObjects_RemoveAt(game::simulation::CDecoObjects *self, int x, int y, uint32_t old, int arg4, int arg5)
{
    const int32_t result = self->RemoveAt(x, y, old, arg4, arg5);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x40FC10 (thiscall, four arguments: x, y, word0C, slot10Answer; ret 0x10): the cell index is y * Size() + x (Size at 0x6829A8,
   signed). The id is the word of the object store (0x6829A4) at the cell; DeleteCellObject (0x40EA50, stdcall) deletes it, and
   RemoveAt (x, y, word0C, slot10Answer, 1) runs after it. The eax of RemoveAt is returned. */
int32_t game::simulation::CDecoObjects::SetCellMarks(int x, int y, int word0C, int slot10Answer)
{
    const game::map::Landscape land = game::map::Landscape::Get();
    const int cell = land.Size() * y + x;
    const int id = static_cast<int>(land.ObjectStore()[cell]);
    DeleteCellObject(id);
    return RemoveAt(x, y, static_cast<uint32_t>(word0C), slot10Answer, 1);
}

int32_t CC_THISCALL S4R_CDecoObjects_SetCellMarks(game::simulation::CDecoObjects *self, int x, int y, int word0C, int slot10Answer)
{
    const int32_t result = self->SetCellMarks(x, y, word0C, slot10Answer);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x40EAE0 (thiscall, four stack arguments: kind, flag, endA, endB; ret 0x10): the 8-byte record of the kind at this + 0x962C:
   the flag is its byte 0, endA its byte 3 and endB its byte 4, each stored to its pointer (endA and endB as dwords). */
void game::simulation::CDecoObjects::ReadKindRecord(uint32_t kind, uint8_t *flag, uint32_t *endA, uint32_t *endB)
{
    const KindRecord *table = reinterpret_cast<const KindRecord *>(reinterpret_cast<const uint8_t *>(this) + 0x962C);
    const KindRecord &rec = table[kind];
    *flag = rec.flag;
    *endA = rec.endA;
    *endB = rec.endB;
}

void CC_THISCALL S4R_CDecoObjects_ReadKindRecord(game::simulation::CDecoObjects *self, uint32_t kind, uint8_t *flag, uint32_t *endA, uint32_t *endB)
{
    self->ReadKindRecord(kind, flag, endA, endB);
    S4R_NO_TAIL_JUMP();
}
