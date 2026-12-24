/*
 * GfxRecordTable.cpp - 0x18C0C510 (rebuilt).
 */
#include "s4.h"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxRecordTable.hpp"

namespace engine::gfxengine {

void GfxRecordTable::Append(uint32_t a0, uint32_t a1, uint32_t a2, uint8_t a3, uint8_t a4, uint8_t a5, uint8_t a6,
                            uint8_t a7)
{
    int32_t index = Count();
    GfxRecord &record = Table()[index];
    record.x = a0;
    record.y = a1;
    record.z = a2;
    record.flagA = a3;
    record.flagB = a4;
    record.flagC = a7;
    record.flagD = uint8_t(a5 | a6);

    ++index;
    Count() = index;
    if (index < kCapacity)
        return;
    Flush();
}

void GfxRecordTable::Flush()
{
    ((void(CC_CDECL *)(void))0x18C0C320)();
}

uint32_t GfxRecordTable::Clear()
{
    GAME_VAR(uint8_t, 0x18C60F04) = 0;
    Count() = 0;
    return 0; /* the original's xor eax, eax: the return value stays in eax */
}

uint32_t CC_CDECL S4R_GfxRecordTable_Clear()
{
    return GfxRecordTable::Clear();
}

void CC_CDECL S4R_GfxRecordTable_Append(uint32_t a0, uint32_t a1, uint32_t a2, uint8_t a3, uint8_t a4, uint8_t a5,
                                        uint8_t a6, uint8_t a7)
{
    GfxRecordTable::Append(a0, a1, a2, a3, a4, a5, a6, a7);
    S4R_NO_TAIL_JUMP();
}

} // namespace engine::gfxengine
