/* game/UnownedThiscallHelpers_Sweep11.cpp - the three thiscall functions of UnownedThiscallHelpers_Sweep11.hpp. */
#include "msvc6.h"
#include "game/UnownedThiscallHelpers_Sweep11.hpp"
#include "game/CellWordTable.hpp"

/* 0x50C720 (thiscall, two stack arguments; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_CellWordAtSelfRow_50C720(void *self, uint32_t column, uint32_t flag)
{
    const uint32_t row = *reinterpret_cast<const uint32_t *>(static_cast<const uint8_t *>(self) + 0xC);
    uint32_t result = S4R_LookupCellWord(row, column, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50CCB0 (thiscall, no arguments; plain ret) */
void CC_THISCALL S4R_CallSlot8OnListed_50CCB0(void *self)
{
    uint8_t *base = static_cast<uint8_t *>(self);
    for (int32_t index = 0; index < *reinterpret_cast<const int32_t *>(base + 0x48); ++index) {
        void *element = reinterpret_cast<void *const *>(base + 0x4C)[index];
        ((void (CC_THISCALL *)(void *))VFUNC(element, 8))(element);
    }
    S4R_NO_TAIL_JUMP();
}

/* 0x5232C0 (thiscall, one stack argument; ret 4; returns eax) */
int32_t CC_THISCALL S4R_CountBytesWithMask_5232C0(void *self, uint8_t mask)
{
    const uint8_t *cells = static_cast<const uint8_t *>(self) + 4;
    int32_t count = 0;
    for (uint32_t index = 0; index < 0x8000u; ++index) {
        if ((cells[index] & mask) == mask) {
            ++count;
        }
    }
    S4R_NO_TAIL_JUMP();
    return count;
}
