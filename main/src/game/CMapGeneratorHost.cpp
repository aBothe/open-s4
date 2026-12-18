/**
 * @file CMapGeneratorHost.cpp
 * @brief CMapGeneratorHost (slot 0, 0x4F16E0)
 */

#include "s4.h"
#include "game/CMapGeneratorHost.hpp"

/* 0x4F16E0 (thiscall, one argument, ret 4; virtual slot 0): returns 2. The argument is not read. */
int32_t CMapGeneratorHost::Slot0(int32_t unused)
{
    (void)unused;
    return 2;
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

/* 0x4F16F0 (thiscall, no arguments; ret 0; virtual slot 3): the int32 at +0xD0 */
int32_t CMapGeneratorHost::ReturnField0D0()
{
    return *reinterpret_cast<const int32_t *>(reinterpret_cast<const char *>(this) + 0xD0);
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
