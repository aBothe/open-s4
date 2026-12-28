/**
 * @file CDecoObjects.cpp
 * @brief CDecoObjects (our name, no RTTI; the deco object manager at 0x682A38): the pool's alloc and free thunks
 * @details
 *   The manager holds the deco objects' `util::BlockPool` first, and a saved flag byte at +0x1C. `AllocBlock` (0x40DCD0, cdecl,
 *   size; ret 0) and `FreeBlock` (0x40DD40, cdecl, block; ret 0) are `util::BlockPool::AllocBlock/FreeBlock` on that pool (the
 *   "Sizes mismatch." check, refill and debug mark; the debug unmark). The scalar deleting destructors of the tree, stone, plant,
 *   mushroom, hive and shadow herb objects call `FreeBlock`.
 *   The cell functions `SetCellMarks` (0x40FC10), `RemoveAt` (0x40E9A0, the mushroom farmer) and `ReadKindRecord` (0x40EAE0) are
 *   ported here, as is `UpdateCell` (0x40FCC0, the landscape tick), in its own file (names are guesses). The gardener, mushroom farmer, landscape
 *   tick and the deco save write read the object only through `CDecoObjects::Instance()`.
 *   Checked: checkrets 0 mismatches; seed traces on Romans 1 and the dark test map identical with the two hooks skipped and with the
 *   baselines (`AllocBlock` ran 239 times on Romans 1); a random map exits normally. Not reached: `FreeBlock`, the three cell
 *   functions' call sites and the deco save.
 */

#include "engine/ExeImage.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/objects/CDecoObject.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/CTiling.hpp"
#include "WrapperTrace.hpp"
#include "game/CGameType.hpp"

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

/* 0x4100E0 (thiscall on the deco manager, no arguments; ret 0): the ObjectInfo.xml loader, LoadObjectInfo (CDecoObjects_LoadObjectInfo.cpp) */
#define LoadObjectInfoXml ((void (CC_THISCALL *)(CDecoObjects *))EXE_ADDRESS(0x004100E0u))

/* 0x40EAC0 (thiscall, no arguments; ret 0). The listing: al = isObjectInfoLoaded; when it is 0 the call 0x4100E0 (thiscall on this, the
   ObjectInfo.xml loader, not rebuilt; its SEH frame is kept by the original, not reproduced here); then isObjectInfoLoaded = 1. */
void game::simulation::CDecoObjects::EnsureObjectInfoLoaded()
{
    if (isObjectInfoLoaded == 0)
        LoadObjectInfoXml(this);
    isObjectInfoLoaded = 1;
}

void CC_THISCALL S4R_CDecoObjects_ClearCells(game::simulation::CDecoObjects *self)
{
    self->ClearCells();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CDecoObjects_EnsureObjectInfoLoaded(game::simulation::CDecoObjects *self)
{
    self->EnsureObjectInfoLoaded();
    S4R_NO_TAIL_JUMP();
}

/* 0x40E8D0 (thiscall on this, five arguments x, y, value, variant, pooled; ret 0x14; not virtual). Two calls, both on this (ecx): first
   CreateObject (0x40EFD0) with the five arguments and two zeros, then 0x40EB20 with (x, y, value, 0) (ret 0x10). The result is the eax of the first call: the
   original stores it in the fifth argument's slot and reads it back after the second call. */
uint32_t game::simulation::CDecoObjects::MarkCell(int x, int y, int value, int variant, int pooled)
{
    /* 0x40EFD0 */
    const uint32_t result = static_cast<uint32_t>(CreateObject(x, y, value, variant, pooled, 0, nullptr));
    /* 0x0040EB20: MarkKindCells (x, y, value, 0) */
    MarkKindCells(x, y, static_cast<uint32_t>(value), 0);
    return result;
}

uint32_t CC_THISCALL S4R_CDecoObjects_MarkCell(game::simulation::CDecoObjects *self, int x, int y, int value, int variant, int pooled)
{
    uint32_t result = self->MarkCell(x, y, value, variant, pooled);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x40EA10 (thiscall, one argument: the id; ret 4): see the header. The original reads the table entry and its position and the type
   before the call, and passes its ecx (this) on to 0x40ECA0 without writing it first; the deletion gets the global object list. */
void game::simulation::CDecoObjects::RemoveObject(int id)
{
    if (id == 0)
        return;
    game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[static_cast<unsigned>(id)];
    const int x = obj->pos.X();
    const int y = obj->pos.Y();
    const int objectType = obj->type;
    /* 0x40ECA0: ClearKindCells (x, y, objectType, 0) */
    ClearKindCells(x, y, static_cast<uint32_t>(objectType), 0);
    game::simulation::CObjectList::Instance().Delete(id);
}

void CC_THISCALL S4R_CDecoObjects_RemoveObject(game::simulation::CDecoObjects *self, int id)
{
    self->RemoveObject(id);
    S4R_NO_TAIL_JUMP();
}

/* 0x40E9A0 (thiscall, five arguments: x, y, old, variant, pooled; ret 0x14): CreateObject (0x40EFD0) with x, y, old, variant, pooled, 0, 0;
   returns its eax. */
int game::simulation::CDecoObjects::RemoveAt(int x, int y, uint32_t old, int variant, int pooled)
{
    return CreateObject(x, y, static_cast<int>(old), variant, pooled, 0, nullptr);
}

int32_t CC_THISCALL S4R_CDecoObjects_RemoveAt(game::simulation::CDecoObjects *self, int x, int y, uint32_t old, int variant, int pooled)
{
    const int32_t result = self->RemoveAt(x, y, old, variant, pooled);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x40FC10 (thiscall, four arguments: x, y, objectType, slot10Answer; ret 0x10): the cell index is y * Size() + x (Size at 0x6829A8,
   signed). The id is the word of the object store (0x6829A4) at the cell; DeleteCellObject (0x40EA50, stdcall) deletes it, and
   RemoveAt (x, y, objectType, slot10Answer, 1) runs after it. The eax of RemoveAt is returned. */
int32_t game::simulation::CDecoObjects::SetCellMarks(int x, int y, int objectType, int slot10Answer)
{
    const game::map::Landscape land = game::map::Landscape::Get();
    const int cell = land.Size() * y + x;
    const int id = static_cast<int>(land.ObjectStore()[cell]);
    DeleteCellObject(id);
    return RemoveAt(x, y, static_cast<uint32_t>(objectType), slot10Answer, 1);
}

int32_t CC_THISCALL S4R_CDecoObjects_SetCellMarks(game::simulation::CDecoObjects *self, int x, int y, int objectType, int slot10Answer)
{
    const int32_t result = self->SetCellMarks(x, y, objectType, slot10Answer);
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

namespace {

/* The ring tables of the game: the offset pairs at 0x66E6EC (dx at +4k, dy at +4k+1, signed bytes) and the 16-bit range words
   at 0x66E5BC (one per index, 4-byte stride). Both are read by 0x40E730, 0x40EB20 and 0x40ECA0 in the same way. */
const uintptr_t kRingOffsets = EXE_ADDRESS(0x0066E6EC);
const uintptr_t kRangeWords = EXE_ADDRESS(0x0066E5BC);
/* the full ring of the pile walks: 100 entries (0x66E6EC up to 0x66E87C) */
constexpr uint32_t kFullRingCount = 100;

int32_t RingDx(uint32_t k) { return *reinterpret_cast<const int8_t *>(kRingOffsets + 4u * k); }
int32_t RingDy(uint32_t k) { return *reinterpret_cast<const int8_t *>(kRingOffsets + 4u * k + 1u); }
uint32_t RangeWord(uint32_t index) { return *reinterpret_cast<const uint16_t *>(kRangeWords + 4u * index); }

/* the map width, the cell flag bytes, the word table of 0x6829A4 and the word table of 0x681E08 (all through Landscape) */
int32_t MapWidth() { return game::map::Landscape::Get().Size(); }
uint8_t *CellFlags() { return game::map::Landscape::Get().CellFlags(); }
uint16_t *WordTable6829A4() { return game::map::Landscape::Get().ObjectStore(); }
uint16_t *WordTable681E08() { return game::map::Landscape::Get().CellWords(); }

/* the flag byte of the cell (x, y) at W * y + x (no test of the bounds, as the original) */
uint8_t *FlagAt(int32_t x, int32_t y)
{
    return CellFlags() + (static_cast<uint32_t>(MapWidth()) * static_cast<uint32_t>(y) + static_cast<uint32_t>(x));
}

/* the cell (x, y) is inside the map: both coordinates are below W as unsigned values */
bool InMap(int32_t x, int32_t y)
{
    const uint32_t width = static_cast<uint32_t>(MapWidth());
    return static_cast<uint32_t>(x) < width && static_cast<uint32_t>(y) < width;
}

/* the flag bits of the cell (x, y) are set (set) or cleared (not set) */
void ApplyCellBit(int32_t x, int32_t y, uint8_t bit, bool set)
{
    uint8_t *cell = FlagAt(x, y);
    *cell = set ? static_cast<uint8_t>(*cell | bit) : static_cast<uint8_t>(*cell & ~bit);
}

/* the tiling object (the pointer at 0x5F916C, read on every call) gets its virtual slot with (x, y): thiscall, ret 8.
   The slots are CTiling::ExcludeCellRing (3), SetCellBit9 (4), ClearExcludedCellRing (5) and ClearCellBit9 (6). */
/* the four slots of CTiling taking (x, y) are called directly (each has one body in the family, rebuilt); any other slot
   keeps the vtable call */
static void CallTilingExcludeCellRing(game::map::CTiling *tiling, int32_t x, int32_t y)
{
    S4R_COUNT_WRAPPER(CTiling_ExcludeCellRing);
    if (S4R_WRAPPER_VIRTUAL(CTiling_ExcludeCellRing))
        ((void (CC_THISCALL *)(void *, int32_t, int32_t))VFUNC(tiling, 3))(tiling, x, y);
    else
        tiling->ExcludeCellRing(x, y);
}

static void CallTilingSetCellBit9(game::map::CTiling *tiling, int32_t x, int32_t y)
{
    S4R_COUNT_WRAPPER(CTiling_SetCellBit9);
    if (S4R_WRAPPER_VIRTUAL(CTiling_SetCellBit9))
        ((void (CC_THISCALL *)(void *, int32_t, int32_t))VFUNC(tiling, 4))(tiling, x, y);
    else
        tiling->SetCellBit9(x, y);
}

static void CallTilingClearExcludedCellRing(game::map::CTiling *tiling, int32_t x, int32_t y)
{
    S4R_COUNT_WRAPPER(CTiling_ClearExcludedCellRing);
    if (S4R_WRAPPER_VIRTUAL(CTiling_ClearExcludedCellRing))
        ((void (CC_THISCALL *)(void *, int32_t, int32_t))VFUNC(tiling, 5))(tiling, x, y);
    else
        tiling->ClearExcludedCellRing(x, y);
}

static void CallTilingClearCellBit9(game::map::CTiling *tiling, int32_t x, int32_t y)
{
    S4R_COUNT_WRAPPER(CTiling_ClearCellBit9);
    if (S4R_WRAPPER_VIRTUAL(CTiling_ClearCellBit9))
        ((void (CC_THISCALL *)(void *, int32_t, int32_t))VFUNC(tiling, 6))(tiling, x, y);
    else
        tiling->ClearCellBit9(x, y);
}

void CallTilingCell(uint32_t slot, int32_t x, int32_t y)
{
    game::map::CTiling *tiling = game::map::CTiling::Current();
    switch (slot) {
    case 3:
        CallTilingExcludeCellRing(tiling, x, y);
        return;
    case 4:
        CallTilingSetCellBit9(tiling, x, y);
        return;
    case 5:
        CallTilingClearExcludedCellRing(tiling, x, y);
        return;
    case 6:
        CallTilingClearCellBit9(tiling, x, y);
        return;
    default:
        break;
    }
    typedef void (CC_THISCALL *Fn)(game::map::CTiling *, int32_t, int32_t);
    reinterpret_cast<Fn>(VFUNC(tiling, slot))(tiling, x, y);
}

/* the shared body of MarkKindCells (set, ring slot 3, pile slot 4) and ClearKindCells (clear, ring slot 5, pile slot 6) */
void UpdateKindCells(game::simulation::CDecoObjects *self, int32_t x, int32_t y, uint32_t kind, uint32_t pileFlag, bool set,
                     uint32_t ringSlot, uint32_t pileSlot)
{
    uint8_t flag = 0;
    uint32_t endA = 0;
    uint32_t endB = 0;
    self->ReadKindRecord(kind, &flag, &endA, &endB);
    const bool withPile = static_cast<uint8_t>(pileFlag) != 0;

    if (flag != 0) {
        ApplyCellBit(x, y, 0x02, set);
        ApplyCellBit(x, y, 0x40, set);
    } else {
        /* the first 'count' ring offsets (count = the range word of endA): the virtual ring call, then bit 0x40 */
        const uint32_t count = RangeWord(endA);
        for (uint32_t k = 0; k < count; ++k) {
            const int32_t nx = x + RingDx(k);
            const int32_t ny = y + RingDy(k);
            CallTilingCell(ringSlot, nx, ny);
            ApplyCellBit(nx, ny, 0x40, set);
            if (withPile)
                CallTilingCell(pileSlot, nx, ny);
        }
    }

    /* the offsets from the range word of endA up to the one of endB: bit 0x40 only */
    const uint32_t start = RangeWord(endA);
    const uint32_t end = RangeWord(endB);
    for (uint32_t i = start; i < end; ++i)
        ApplyCellBit(x + RingDx(i), y + RingDy(i), 0x40, set);

    if (withPile) {
        for (uint32_t k = 0; k < kFullRingCount; ++k)
            CallTilingCell(pileSlot, x + RingDx(k), y + RingDy(k));
    }
}

/* one draw of the game's random generator (CGameType at 0xA326C0, its CRandom at +0x2C): returns the new seed */
uint32_t DrawSeed() { return game::CGameType::Current()->random.Step(); }

} /* namespace */

/* 0x40EE20 (stdcall, three arguments: kind, a, b; ret 0xC; ecx is not read). Kinds 0 to 7 come from the jump table at 0x40EFA8:
   0 -> 0xA2, 1 -> 0xD3, 2 -> (see below), 3 -> 0xD1 or 0xD2, 4 -> 0xD4, 0xD5 or 0xD6, 5 -> 0xD8, 6 -> 0xD9, 7 -> 0xFF; any other
   kind gives 0. Kind 2: a == 2 gives 0xB or 0xD plus the bit 16 of a draw (0xB when (b & 0xF0) is 0x40); a == 4 gives 0xB the same
   way when (b & 0xF0) is 0x40, else 0xF or 0x11 plus the bit 0 of the draw's upper word (0xF when the word's bits 1 and 2 are set);
   other a give 9 plus the bit 16 of a draw. A draw is one step of the random generator (counter up, seed = seed * 0x6C078965 + 1). */
uint32_t game::simulation::CDecoObjects::ChooseCode(uint32_t kind, uint32_t a, uint32_t b)
{
    switch (kind) {
    case 0:
        return 0xA2;
    case 1:
        return 0xD3;
    case 2: {
        if (a == 2)
            return ((b & 0xF0) == 0x40 ? 0xBu : 0xDu) + ((DrawSeed() >> 16) & 1);
        if (a == 4) {
            if ((b & 0xF0) == 0x40)
                return 0xB + ((DrawSeed() >> 16) & 1);
            const uint32_t v = DrawSeed() >> 16;
            return ((v & 6) != 0 ? 0xFu : 0x11u) + (v & 1);
        }
        return 9 + ((DrawSeed() >> 16) & 1);
    }
    case 3:
        return (DrawSeed() & 0xFFFF0000u) < 0x80000000u ? 0xD1 : 0xD2;
    case 4: {
        const uint32_t v = DrawSeed() >> 16;
        if (v < 0x4CCC)
            return 0xD4;
        return v < 0xB333 ? 0xD5 : 0xD6;
    }
    case 5:
        return 0xD8;
    case 6:
        return 0xD9;
    case 7:
        return 0xFF;
    default:
        return 0;
    }
}

uint32_t CC_STDCALL S4R_CDecoObjects_ChooseCode(uint32_t kind, uint32_t a, uint32_t b)
{
    const uint32_t result = game::simulation::CDecoObjects::ChooseCode(kind, a, b);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x40EB20 (thiscall, four stack arguments: x, y, kind, pileFlag; ret 0x10). The kind record gives the flag and the two range words;
   see UpdateKindCells (ring: slot 3 and the bit 0x40, pile: slot 4). Its eax is not read by any caller. */
void game::simulation::CDecoObjects::MarkKindCells(int32_t x, int32_t y, uint32_t kind, uint32_t pileFlag)
{
    UpdateKindCells(this, x, y, kind, pileFlag, true, 3, 4);
}

void CC_THISCALL S4R_CDecoObjects_MarkKindCells(game::simulation::CDecoObjects *self, int32_t x, int32_t y, uint32_t kind, uint32_t pileFlag)
{
    self->MarkKindCells(x, y, kind, pileFlag);
    S4R_NO_TAIL_JUMP();
}

/* 0x40ECA0 (thiscall, four stack arguments: x, y, kind, pileFlag; ret 0x10): the inverse of MarkKindCells (ring: slot 5 and the bit 0x40
   cleared, pile: slot 6). Its eax is not read by any caller. */
void game::simulation::CDecoObjects::ClearKindCells(int32_t x, int32_t y, uint32_t kind, uint32_t pileFlag)
{
    UpdateKindCells(this, x, y, kind, pileFlag, false, 5, 6);
}

void CC_THISCALL S4R_CDecoObjects_ClearKindCells(game::simulation::CDecoObjects *self, int32_t x, int32_t y, uint32_t kind, uint32_t pileFlag)
{
    self->ClearKindCells(x, y, kind, pileFlag);
    S4R_NO_TAIL_JUMP();
}

/* 0x40E730 (thiscall, five stack arguments: x, y, kind, pileFlag, endBOffset; ret 0x14). The cell and the ring must be inside the map with no
   blocking flag (0x7B). With pileFlag == 0 the cell's word of 0x6829A4 must be zero too. The record's flag 0 gives the first ring
   (count = the range word of endA): each cell needs a zero word of 0x681E08 and no blocking flag. The second walk runs from the
   range word of endA to the range word of endB + endBOffset with the blocking flag test only. The original writes the record's flag byte
   into the pileFlag slot of its stack; nothing reads it after that, so a local is used. */
bool game::simulation::CDecoObjects::TestKindCells(int32_t x, int32_t y, uint32_t kind, uint32_t pileFlag, uint32_t endBOffset)
{
    if (!InMap(x, y))
        return false;
    const uint32_t index = static_cast<uint32_t>(MapWidth()) * static_cast<uint32_t>(y) + static_cast<uint32_t>(x);
    if (CellFlags()[index] & 0x7B)
        return false;
    if (static_cast<uint8_t>(pileFlag) == 0 && WordTable6829A4()[index] != 0)
        return false;

    uint8_t flag = 0;
    uint32_t endA = 0;
    uint32_t endB = 0;
    ReadKindRecord(kind, &flag, &endA, &endB);

    if (flag == 0) {
        const uint32_t count = RangeWord(endA);
        for (uint32_t k = 0; k < count; ++k) {
            const int32_t nx = x + RingDx(k);
            const int32_t ny = y + RingDy(k);
            if (!InMap(nx, ny))
                return false;
            const uint32_t cell = static_cast<uint32_t>(MapWidth()) * static_cast<uint32_t>(ny) + static_cast<uint32_t>(nx);
            if (WordTable681E08()[cell] != 0)
                return false;
            if (CellFlags()[cell] & 0x7B)
                return false;
        }
    }

    const uint32_t start = RangeWord(endA);
    const uint32_t end = RangeWord(endB + endBOffset);
    for (uint32_t i = start; i < end; ++i) {
        const int32_t nx = x + RingDx(i);
        const int32_t ny = y + RingDy(i);
        if (!InMap(nx, ny))
            return false;
        const uint32_t cell = static_cast<uint32_t>(MapWidth()) * static_cast<uint32_t>(ny) + static_cast<uint32_t>(nx);
        if (CellFlags()[cell] & 0x7B)
            return false;
    }
    return true;
}

bool CC_THISCALL S4R_CDecoObjects_TestKindCells(game::simulation::CDecoObjects *self, int32_t x, int32_t y, uint32_t kind, uint32_t pileFlag, uint32_t endBOffset)
{
    const bool result = self->TestKindCells(x, y, kind, pileFlag, endBOffset);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4105E0 (thiscall on this, three stack arguments: x, y, flag; ret 0xC; returns eax; see the header). The cell index is
   width * y + x (signed). The id of the cell is cleared only on the buildOver path, as the original does. The byte table of
   0x681E0C is cleared on both paths at the end. */
int32_t game::simulation::CDecoObjects::RemoveCellObject(int32_t x, int32_t y, uint32_t flag)
{
    return RemoveCellObjectWithA4(x, y, flag, 0);
}

/* 0x410690 (thiscall, three stack arguments: x, y, flag; ret 0xC; returns eax): the body of 0x4105E0 with a4 = 1 for the
   ClearKindCells call (0x4105E0 passes 0). Everything else is the same: the id check, the buildOver path (the id cleared),
   RemoveObject for flag low byte 0 and the level byte cleared on both paths. */
int32_t game::simulation::CDecoObjects::RemoveCellObjectWithA4(int32_t x, int32_t y, uint32_t flag, uint32_t pileFlag)
{
    const int32_t cell = MapWidth() * y + x;
    uint16_t *const ids = WordTable6829A4();
    const uint32_t id = ids[cell];
    if (id == 0)
        return 0;
    game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[id];
    if (obj == nullptr || obj->kind != game::simulation::ObjectKind::DecoObject)
        return -1;
    const uint8_t buildOver = static_cast<uint8_t>(static_cast<const game::simulation::CDecoObject *>(obj)->buildOver);
    if (buildOver != 0) {
        ids[cell] = 0;
        ClearKindCells(x, y, static_cast<uint32_t>(obj->type), pileFlag);
    } else if (static_cast<uint8_t>(flag) == 0) {
        RemoveObject(static_cast<int>(id));
    }
    game::map::Landscape::Get().LevelBytes()[cell] = 0;
    return 1;
}

/* 0x40E920 (thiscall, five stack arguments: x, y, kind, variant, pooled; ret 0x14; returns eax). The order of the original: CreateObject
   first, then the cell's object id is read (the size and the store are read after the call, as the original does). The object
   of that id must be a deco object (kind 0x20) with the word +0xC equal to kind; then MarkKindCells (x, y, kind, 1). */
int game::simulation::CDecoObjects::CreateObjectMarkingKind(int x, int y, int kind, int variant, int pooled)
{
    const int result = CreateObject(x, y, kind, variant, pooled, 0, nullptr);
    const game::map::Landscape land = game::map::Landscape::Get();
    const uint32_t id = land.ObjectStore()[land.Size() * y + x];
    if (id != 0) {
        game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[id];
        if (obj != nullptr && obj->kind == game::simulation::ObjectKind::DecoObject
            && static_cast<uint32_t>(obj->type) == static_cast<uint32_t>(kind))
            MarkKindCells(x, y, static_cast<uint32_t>(kind), 1);
    }
    return result;
}

int CC_THISCALL S4R_CDecoObjects_CreateObjectMarkingKind(game::simulation::CDecoObjects *self, int x, int y, int kind, int variant, int pooled)
{
    const int result = self->CreateObjectMarkingKind(x, y, kind, variant, pooled);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x40E9D0 (thiscall, seven stack arguments; ret 0x1C; returns eax): CreateObject (0x40EFD0) with the sixth argument's low byte
   as the pooled flag. The stack order of the original: arg1 x, arg2 y, arg3 kind, arg4 variant, arg5 id, arg6 flag byte, arg7 stream.
   The callee gets (x, y, kind, variant, flag, id, stream), the flag as 0 or 1. Checked in the listing: test al, al; je; push 0 or 1. */
int game::simulation::CDecoObjects::CreateObjectByteFlag(int x, int y, int kind, int variant, int id, uint8_t pooledByte, void *stream)
{
    return CreateObject(x, y, kind, variant, pooledByte != 0 ? 1 : 0, id, stream);
}

int CC_THISCALL S4R_CDecoObjects_CreateObjectByteFlag(game::simulation::CDecoObjects *self, int x, int y, int kind, int variant, int id, uint8_t pooledByte, void *stream)
{
    const int result = self->CreateObjectByteFlag(x, y, kind, variant, id, pooledByte, stream);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the hook of 0x410690: its three stack arguments (ret 0xC); the a4 of ClearKindCells is 1 */
int32_t CC_THISCALL S4R_CDecoObjects_RemoveCellObjectWithA4(game::simulation::CDecoObjects *self, int32_t x, int32_t y, uint32_t flag)
{
    const int32_t result = self->RemoveCellObjectWithA4(x, y, flag, 1);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x410E90 (cdecl, one argument: the size; ret 0): the same AllocBlock on the deco pool (util::BlockPool::AllocBlock on the pool at
   0x682A38, the "Sizes mismatch." check, the refill and the debug mark), so the member serves */
void *CC_CDECL S4R_CDecoObjects_AllocBlock_410E90(int size) { return game::simulation::CDecoObjects::AllocBlock(size); }

int32_t CC_THISCALL S4R_CDecoObjects_RemoveCellObject(game::simulation::CDecoObjects *self, int32_t x, int32_t y, uint32_t flag)
{
    const int32_t result = self->RemoveCellObject(x, y, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4E5570: the columns in the outer loop, the rows in the inner one; the map size is read again for every test */
void game::simulation::CDecoObjects::MarkLoadedKindCells()
{
    const game::map::Landscape land = game::map::Landscape::Get();
    for (int x = 0; x < land.Size(); x++) {
        for (int y = 0; y < land.Size(); y++) {
            const int      cell = land.Size() * y + x;
            const unsigned marked = land.CellFlags()[cell] & 2;
            const game::simulation::ObjectBase *const object = game::simulation::CObjectList::Instance()[land.ObjectStore()[cell]];
            if (object != nullptr && (object->type == 0x6B || object->type == 0x6D) && marked == 0)
                Instance().MarkKindCells(x, y, object->type, 1);
        }
    }
}

void CC_CDECL S4R_CDecoObjects_MarkLoadedKindCells()
{
    game::simulation::CDecoObjects::MarkLoadedKindCells();
    S4R_NO_TAIL_JUMP();
}
