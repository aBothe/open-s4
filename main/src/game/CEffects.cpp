/**
 * @file CEffects.cpp
 * @brief CEffects (RTTI, vtable 0x5D6F74): the table accessors at 0x4A3B40 and the other entries not yet rebuilt
 */

#include "s4.h"
#include "game/CEffects.hpp"

/* 0x4A3B40 (thiscall, one argument, ret 4): the int32 at this + index * 4 + 0x441B8 */
int32_t CEffects::ReadTable441B8(int32_t index)
{
    return *reinterpret_cast<const int32_t *>(reinterpret_cast<const char *>(this) + static_cast<uintptr_t>(static_cast<uint32_t>(index)) * 4 + 0x441B8);
}

/* 0x4A3D50 (thiscall, one argument, ret 4): the int32 at this + index * 4 + 0x401B0 */
int32_t CEffects::ReadTable401B0(int32_t index)
{
    return *reinterpret_cast<const int32_t *>(reinterpret_cast<const char *>(this) + static_cast<uintptr_t>(static_cast<uint32_t>(index)) * 4 + 0x401B0);
}

int32_t CC_THISCALL S4R_CEffects_ReadTable441B8(CEffects *self, int32_t index)
{
    const int32_t result = self->ReadTable441B8(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CEffects_ReadTable401B0(CEffects *self, int32_t index)
{
    const int32_t result = self->ReadTable401B0(index);
    S4R_NO_TAIL_JUMP();
    return result;
}
