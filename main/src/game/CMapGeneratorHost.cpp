/**
 * @file CMapGeneratorHost.cpp
 * @brief CMapGeneratorHost (slots 0 to 9: 0x4F16E0, 0x4F1860, 0x4F1930, 0x4F16F0, 0x4F1700, 0x4F1710, 0x4F1C30, 0x4F1720,
 *        0x4F1730)
 */

#include "engine/ExeImage.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/map/Landscape.hpp"
#include "game/CellOffsetTable.hpp"
#include "s4.h"
#include "game/CMapGeneratorHost.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "io/CMapFile.hpp"

#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))
#define OPERATOR_NEW(bytes) msvc6::OperatorNew((bytes))

/* 0x4F16E0 (thiscall, one argument, ret 4; virtual slot 0): returns 2. The argument is not read. */
int32_t CMapGeneratorHost::Slot0(int32_t unused)
{
    (void)unused;
    return 2;
}

/* 0x4F1860 (thiscall, one argument (not read), ret 4; virtual slot 1). The steps follow the listing in order. The return
   value is eax at the exit: the count when it is above 0, otherwise 0 (the loop leaves eax at the count). */
int32_t CMapGeneratorHost::Init(uint32_t unused)
{
    (void)unused;
    Cleanup();

    const int32_t dim = mapSideCells;
    isInitialized = 1;
    cellCount = static_cast<int32_t>(static_cast<uint32_t>(dim) * static_cast<uint32_t>(dim));

    ResetSubBlock();

    field0D4 = field2C;
    field120 = 0;
    field124 = 0;
    field128 = 0;
    field12C = 0;
    field130 = 0;
    field134 = 0;
    widthCells = dim;
    field124 = field2C;
    field12C = mapSideCells;

    const uint32_t bytes = static_cast<uint32_t>(cellCount) << 2;
    cells138 = static_cast<uint8_t *>(OPERATOR_NEW(bytes));
    __builtin_memset(cells138, 0, bytes);
    cells13C = static_cast<uint8_t *>(OPERATOR_NEW(bytes));
    __builtin_memset(cells13C, 0, bytes);

    /* for i = 1 .. count: the byte at 4 * i - 3 of the first array (the +1 byte of dword i - 1) is set to 7 */
    const int32_t n = cellCount;
    for (int32_t i = 1; i <= n; ++i)
        cells138[4 * i - 3] = 7;

    return n > 0 ? n : 0;
}

/* 0x4F1930 (thiscall, no arguments; ret 0; virtual slot 2) */
void CMapGeneratorHost::MarkCellsByKindTable()
{
    if (isInitialized == 0)
        return;

    uint8_t *kinds = cells138 + 1;
    uint8_t *marks = cells13C + 2;
    for (int32_t i = 0; i < cellCount; ++i) {
        SetVerticalNibble(i);
        const uint8_t kind = *kinds;
        if ((game::map::Landscape::KindFlags(kind) & 0x10) != 0)
            *marks |= 1;
        kinds += 4;
        marks += 4;
    }
}

/* 0x4F16F0 (thiscall, no arguments; ret 0; virtual slot 3): the int32 at +0xD0 */
int32_t CMapGeneratorHost::ReturnField0D0()
{
    return this->widthCells;
}

/* 0x4F1700 (thiscall, no arguments; ret 0; virtual slot 4): the int32 at +0x138 */
int32_t CMapGeneratorHost::ReturnField138()
{
    return *reinterpret_cast<const int32_t *>(reinterpret_cast<const char *>(this) + 0x138);
}

/* 0x4F1710 (thiscall, no arguments; ret 0; virtual slot 5): the int32 at +0x13C */
int32_t CMapGeneratorHost::ReturnField13C()
{
    return *reinterpret_cast<const int32_t *>(reinterpret_cast<const char *>(this) + 0x13C);
}

/* 0x4F1720 (thiscall, no arguments; ret 0; virtual slot 8): returns false */
bool CMapGeneratorHost::ReturnFalse()
{
    return false;
}

bool CC_THISCALL S4R_CMapGeneratorHost_ReturnFalse(CMapGeneratorHost *self)
{
    const bool result = self->ReturnFalse();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CMapGeneratorHost_ReturnField138(CMapGeneratorHost *self)
{
    const int32_t result = self->ReturnField138();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CMapGeneratorHost_ReturnField13C(CMapGeneratorHost *self)
{
    const int32_t result = self->ReturnField13C();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CMapGeneratorHost_ReturnField0D0(CMapGeneratorHost *self)
{
    const int32_t result = self->ReturnField0D0();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CMapGeneratorHost_Slot0(CMapGeneratorHost *self, int32_t unused)
{
    auto result = self->Slot0(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4F1C30 (thiscall, three arguments: the index, the value A, the value B; ret 0xC; virtual slot 7). The two tables are
   the dwords at +0xD8 and +0xFC (indexed by index * 4, the valid indexes are 1 to 8). The layout of the object is not decoded
   beyond these two tables, so the offsets are named here and not in the body. */
static const int32_t kTableAOffset = 0xD8;
static const int32_t kTableBOffset = 0xFC;
static const int32_t kTablePairFirstIndex = 1;
static const int32_t kTablePairLastIndex = 8;

void CMapGeneratorHost::SetTablePair(int32_t index, int32_t valueA, int32_t valueB)
{
    if (index < kTablePairFirstIndex || index > kTablePairLastIndex)
        return;
    char *self = reinterpret_cast<char *>(this);
    *reinterpret_cast<int32_t *>(self + kTableAOffset + index * 4) = valueA;
    *reinterpret_cast<int32_t *>(self + kTableBOffset + index * 4) = valueB;
}

void CC_THISCALL S4R_CMapGeneratorHost_SetTablePair(CMapGeneratorHost *self, int32_t index, int32_t valueA, int32_t valueB)
{
    self->SetTablePair(index, valueA, valueB);
    S4R_NO_TAIL_JUMP();
}

/* 0x4F1730 (thiscall, one argument: the flags; ret 4; virtual slot 9). The 0x4F1750 stub sets the vtable and jumps to the
   cleanup at 0x4F17D0, which is called here by its address after the vtable store. Returns this. */
CMapGeneratorHost *CMapGeneratorHost::ScalarDeletingDtor(uint32_t flags)
{
    vtable = EXE_ADDRESS(0x005E8DF8u);
    Cleanup();
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

CMapGeneratorHost *CC_THISCALL S4R_CMapGeneratorHost_ScalarDeletingDtor(CMapGeneratorHost *self, uint32_t flags)
{
    CMapGeneratorHost *const result = self->ScalarDeletingDtor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CMapGeneratorHost_Init(CMapGeneratorHost *self, uint32_t unused)
{
    const int32_t result = self->Init(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CMapGeneratorHost_MarkCellsByKindTable(CMapGeneratorHost *self)
{
    self->MarkCellsByKindTable();
    S4R_NO_TAIL_JUMP();
}

/* The offset list of 0x4F1990: the (dx, dy) byte pairs at 0x66E6EC + 4 * k, shared by all kinds. The word at 0x66E5BC + 4 * v
   is the end of the part of the list for the table value v (the end index, not a count of its own). */
static uint32_t OffsetListEnd(uint32_t v)
{
    return GAME_VAR(uint16_t, EXE_ADDRESS(0x0066E5BCu) + 4u * v);
}

static int32_t OffsetDx(uint32_t k)
{
    return game::movement::WalkTables::Spiral()[4u * k];
}

static int32_t OffsetDy(uint32_t k)
{
    return game::CellOffsetTable::Steps()[4u * k];
}

/* 0x4F1990 (thiscall, three stack arguments: x, y, kind; ret 0xC; not a vtable slot; returns bool in al). The steps follow the
   listing in order. Every early return is a return false with nothing written: the writes come after all the checks. The
   table 0x682A38 is read by 0x40EAE0 (thiscall, ret 0x10) into the byte flag, and the dwords endA and endB (the table
   values v14 and v24). The cell (4 bytes per cell): byte 0 is the kind, byte 2 holds the marks. */
bool CMapGeneratorHost::TryPlaceKind(uint32_t x, uint32_t y, uint32_t kind)
{
    const uint32_t width = static_cast<uint32_t>(widthCells);
    if (!(x < width && y < width))
        return false;

    const uint32_t index = width * y + x;
    uint8_t *const cell = cells13C + 4u * index;
    if (cell[0] != 0 || (cell[2] & 0x43) != 0)
        return false;

    /* the record of the kind in the deco table: the flag byte, endA (byte 3) and endB (byte 4), zero-extended */
    uint8_t flag = 0;
    uint32_t endA = 0;
    uint32_t endB = 0;
    game::simulation::CDecoObjects::Instance().ReadKindRecord(kind, &flag, &endA, &endB);

    /* flag 0: the offsets 0 .. OffsetListEnd(endA) - 1 must be inside the map and free (no kind, no mark 0x43) */
    if (flag == 0) {
        const uint32_t count = OffsetListEnd(endA);
        for (uint32_t k = 0; k < count; ++k) {
            const uint32_t nx = x + static_cast<uint32_t>(OffsetDx(k));
            const uint32_t ny = y + static_cast<uint32_t>(OffsetDy(k));
            if (!(nx < width && ny < width))
                return false;
            const uint8_t *const c = cells13C + 4u * (width * ny + nx);
            if (c[0] != 0 || (c[2] & 0x43) != 0)
                return false;
        }
    }

    /* the offsets OffsetListEnd(endA) .. OffsetListEnd(endB) - 1 must be inside the map and not marked 0x43 */
    const uint32_t endIndexB = OffsetListEnd(endB);
    for (uint32_t k = OffsetListEnd(endA); k < endIndexB; ++k) {
        const uint32_t nx = x + static_cast<uint32_t>(OffsetDx(k));
        const uint32_t ny = y + static_cast<uint32_t>(OffsetDy(k));
        if (!(nx < width && ny < width))
            return false;
        const uint8_t *const c = cells13C + 4u * (width * ny + nx);
        if ((c[2] & 0x43) != 0)
            return false;
    }

    /* all checks passed: the kind of the cell (only the low byte of the kind is stored) */
    cell[0] = static_cast<uint8_t>(kind);

    if (flag == 0) {
        /* the offsets 0 .. OffsetListEnd(endA) - 1 get the mark 0x41 (no bounds check, as in the listing) */
        const uint32_t count = OffsetListEnd(endA);
        for (uint32_t k = 0; k < count; ++k) {
            uint8_t *const c = cells13C + 4u * (width * (y + static_cast<uint32_t>(OffsetDy(k))) + x + static_cast<uint32_t>(OffsetDx(k)));
            c[2] |= 0x41;
        }
    } else {
        cell[2] |= 0x42;
    }

    /* the offsets OffsetListEnd(endA) .. OffsetListEnd(endB) - 1 get the mark 0x40 */
    for (uint32_t k = OffsetListEnd(endA); k < endIndexB; ++k) {
        uint8_t *const c = cells13C + 4u * (width * (y + static_cast<uint32_t>(OffsetDy(k))) + x + static_cast<uint32_t>(OffsetDx(k)));
        c[2] |= 0x40;
    }
    return true;
}

bool CC_THISCALL S4R_CMapGeneratorHost_TryPlaceKind(CMapGeneratorHost *self, uint32_t x, uint32_t y, uint32_t kind)
{
    const bool result = self->TryPlaceKind(x, y, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4F1640 (thiscall, one argument: the parameter block; ret 4; returns this). The steps follow the listing: the vtable, then 0x40EAC0
   on the deco table (thiscall, no arguments, not rebuilt), isInitialized and cellCount cleared, ResetSubBlock, the parameter block (0x2E
   dwords) copied to +0x0C, both cell array pointers cleared, mapSideCells clamped to 0x40 .. 0x400 (signed) and its low six bits cleared,
   and field2C clamped to 1 .. 9 (signed). The listing has no EH frame. */
CMapGeneratorHost *CMapGeneratorHost::Construct(const void *params)
{
    vtable = EXE_ADDRESS(0x005E8DF8u);
    game::simulation::CDecoObjects::Instance().EnsureObjectInfoLoaded(); /* 0x40EAC0 on the deco table */
    isInitialized = 0;
    cellCount = 0;
    ResetSubBlock();
    __builtin_memcpy(reinterpret_cast<uint8_t *>(this) + 0x0C, params, 0x2E * 4);
    cells138 = nullptr;
    cells13C = nullptr;

    int32_t dim = mapSideCells;
    if (dim < 0x40)
        dim = 0x40;
    else if (dim > 0x400)
        dim = 0x400;
    mapSideCells = dim & ~0x3F;

    if (field2C < 1)
        field2C = 1;
    else if (field2C > 9)
        field2C = 9;
    return this;
}

CMapGeneratorHost *CC_THISCALL S4R_CMapGeneratorHost_Construct(CMapGeneratorHost *self, const void *params)
{
    CMapGeneratorHost *const result = self->Construct(params);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4F1820 (thiscall, no arguments; ret 0): the 0x5C bytes at +0xC4 are zeroed (rep stosd of 0x17 dwords), then the size 0x5C, 1 and 9
   are stored at +0xC4, +0xC8 and +0xCC. eax is 0 at the exit (the original's callers do not read it). */
void CMapGeneratorHost::ResetSubBlock()
{
    __builtin_memset(reinterpret_cast<uint8_t *>(this) + 0xC4, 0, 0x17 * 4);
    subBlockSize = 0x5C;
    subBlockC8 = 1;
    subBlockCC = 9;
}

void CC_THISCALL S4R_CMapGeneratorHost_ResetSubBlock(CMapGeneratorHost *self)
{
    self->ResetSubBlock();
    S4R_NO_TAIL_JUMP();
}

/* 0x4F17D0 (thiscall, no arguments; ret 0): the cleanup. Does nothing when isInitialized is 0. The second cell array (+0x13C) is deleted
   first, then the first (+0x138); each pointer is cleared after its delete. Then ResetSubBlock, cellCount and isInitialized are cleared. */
void CMapGeneratorHost::Cleanup()
{
    if (isInitialized == 0)
        return;
    if (cells13C != nullptr) {
        OPERATOR_DELETE(cells13C);
        cells13C = nullptr;
    }
    if (cells138 != nullptr) {
        OPERATOR_DELETE(cells138);
        cells138 = nullptr;
    }
    ResetSubBlock();
    cellCount = 0;
    isInitialized = 0;
}

void CC_THISCALL S4R_CMapGeneratorHost_Cleanup(CMapGeneratorHost *self)
{
    self->Cleanup();
    S4R_NO_TAIL_JUMP();
}

/* 0x4F1760 (thiscall, one argument i; ret 4). The first array's record i is e (4 bytes, byte 0 is the kind). up is the kind of record
   i - mapSideCells when i >= mapSideCells (signed), otherwise e's kind; down is the kind of record i + mapSideCells when i < cellCount - mapSideCells (signed),
   otherwise e's kind. d = up - down; n = 8 when d is 0, else (d >> 1) + 8 (arithmetic shift). The low nibble of byte 2 becomes n. */
void CMapGeneratorHost::SetVerticalNibble(int32_t i)
{
    uint8_t *const cells = cells138;
    uint8_t *const e = cells + 4 * i;
    const int32_t kind = e[0];
    const int32_t dim = mapSideCells;

    const int32_t up = (i >= dim) ? cells[4 * (i - dim)] : kind;
    const int32_t down = (i < cellCount - dim) ? cells[4 * (i + dim)] : kind;

    const int32_t d = up - down;
    int32_t n = 8;
    if (d != 0)
        n = (d >> 1) + 8;
    e[2] = static_cast<uint8_t>((e[2] & 0xF0) | (n & 0x0F));
}

void CC_THISCALL S4R_CMapGeneratorHost_SetVerticalNibble(CMapGeneratorHost *self, int32_t i)
{
    self->SetVerticalNibble(i);
    S4R_NO_TAIL_JUMP();
}

/* 0x4F1C60 (thiscall, one argument: the file; ret 4). Four calls of the file's writer 0x404950 (thiscall on the file, five stack
   arguments: kind, sub-kind, data, size, zero; ret 0x14; not rebuilt): kind 1 with the 0x18 bytes at +0x120, kind 0xD with
   cells138 (cellCount * 4 bytes), kind 6 with cells13C (cellCount * 4 bytes) and kind 0xDC with the 0x5C bytes at +0xC4. Sub-kind 0 for all. */
void CMapGeneratorHost::WriteBlocks(io::CMapFile *file)
{
    const uint8_t *const base = reinterpret_cast<const uint8_t *>(this);
    const uint32_t cellBytes = static_cast<uint32_t>(cellCount) << 2;

    file->WriteBlock(1u, 0u, base + 0x120, 0x18u, 0u);
    file->WriteBlock(0xDu, 0u, cells138, cellBytes, 0u);
    file->WriteBlock(6u, 0u, cells13C, cellBytes, 0u);
    file->WriteBlock(0xDCu, 0u, base + 0xC4, 0x5Cu, 0u);
}

void CC_THISCALL S4R_CMapGeneratorHost_WriteBlocks(CMapGeneratorHost *self, io::CMapFile *file)
{
    self->WriteBlocks(file);
    S4R_NO_TAIL_JUMP();
}
