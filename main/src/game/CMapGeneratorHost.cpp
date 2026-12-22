/**
 * @file CMapGeneratorHost.cpp
 * @brief CMapGeneratorHost (slots 0 to 9: 0x4F16E0, 0x4F1860, 0x4F1930, 0x4F16F0, 0x4F1700, 0x4F1710, 0x4F1C30, 0x4F1720,
 *        0x4F1730)
 */

#include "s4.h"
#include "game/CMapGeneratorHost.hpp"

#define OPERATOR_DELETE(block) ((void (CC_CDECL *)(void *))0x005AFEF6)((block))
#define OPERATOR_NEW(bytes) ((void *(CC_CDECL *)(uint32_t))0x005B0242)((bytes))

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
    /* 0x4F17D0: the cleanup of the cell arrays (not rebuilt, called by its address) */
    ((void (CC_THISCALL *)(CMapGeneratorHost *))0x004F17D0u)(this);

    const int32_t dim = dim14;
    flag04 = 1;
    count08 = static_cast<int32_t>(static_cast<uint32_t>(dim) * static_cast<uint32_t>(dim));

    /* 0x4F1820: resets the sub-object at +0xC4 (not rebuilt, called by its address) */
    ((void (CC_THISCALL *)(CMapGeneratorHost *))0x004F1820u)(this);

    field0D4 = field2C;
    field120 = 0;
    field124 = 0;
    field128 = 0;
    field12C = 0;
    field130 = 0;
    field134 = 0;
    field0D0 = dim;
    field124 = field2C;
    field12C = dim14;

    const uint32_t bytes = static_cast<uint32_t>(count08) << 2;
    cells138 = static_cast<uint8_t *>(OPERATOR_NEW(bytes));
    __builtin_memset(cells138, 0, bytes);
    cells13C = static_cast<uint8_t *>(OPERATOR_NEW(bytes));
    __builtin_memset(cells13C, 0, bytes);

    /* for i = 1 .. count: the byte at 4 * i - 3 of the first array (the +1 byte of dword i - 1) is set to 7 */
    const int32_t n = count08;
    for (int32_t i = 1; i <= n; ++i)
        cells138[4 * i - 3] = 7;

    return n > 0 ? n : 0;
}

/* 0x4F1930 (thiscall, no arguments; ret 0; virtual slot 2) */
void CMapGeneratorHost::MarkCellsByKindTable()
{
    if (flag04 == 0)
        return;

    uint8_t *kinds = cells138 + 1;
    uint8_t *marks = cells13C + 2;
    for (int32_t i = 0; i < count08; ++i) {
        /* 0x4F1760 (thiscall, one argument, ret 4): its result is not read */
        ((void (CC_THISCALL *)(CMapGeneratorHost *, int32_t))0x004F1760u)(this, i);
        const uint8_t kind = *kinds;
        if ((GAME_VAR(uint8_t, 0x00681CF8u + kind) & 0x10) != 0)
            *marks |= 1;
        kinds += 4;
        marks += 4;
    }
}

/* 0x4F16F0 (thiscall, no arguments; ret 0; virtual slot 3): the int32 at +0xD0 */
int32_t CMapGeneratorHost::ReturnField0D0()
{
    return *reinterpret_cast<const int32_t *>(reinterpret_cast<const char *>(this) + 0xD0);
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
    vtable = 0x005E8DF8u;
    ((void (CC_THISCALL *)(CMapGeneratorHost *))0x004F17D0u)(this);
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
