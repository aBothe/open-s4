/*
 * EcoKindRules.cpp - the two free functions of EconomyAI.dll on kind numbers (see EcoKindRules.hpp). No class owns them.
 * The thunks at the bottom keep the calling convention and the ret N of each original entry.
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoKindRules.hpp"

namespace engine::economyai {

/* 0x19806C00: mov eax,[esp+4]; add eax,-0xE; cmp eax,4; ja default; jmp [eax*4+0x19806C38]
 * table: 0x19806C2B (mov eax,7), 0x19806C1B (mov eax,8), 0x19806C23 (mov eax,6), 0x19806C13 (mov eax,0xA), 0x19806C13 */
int32_t KindNumber(int32_t kind)
{
    const uint32_t index = static_cast<uint32_t>(kind) - 0xEu;
    switch (index)
    {
    case 0:
        return 7;
    case 1:
        return 8;
    case 2:
        return 6;
    case 3:
    case 4:
        return 10;
    default:
        return 0;
    }
}

/* 0x19805EA0: mov eax,[esp+4]; cmp eax,0xB; je true; cmp eax,0x20; je true; cmp eax,0x25; je true; xor al,al; ret 4 */
uint8_t IsSelectedKind(int32_t kind)
{
    return (kind == 0xB || kind == 0x20 || kind == 0x25) ? 1 : 0;
}

/* ---- hook thunks ---- */

int32_t CC_STDCALL S4R_EcoKindRules_KindNumber(int32_t kind)
{
    const int32_t number = KindNumber(kind);
    S4R_NO_TAIL_JUMP();
    return number;
}

uint8_t CC_STDCALL S4R_EcoKindRules_IsSelectedKind(int32_t kind)
{
    const uint8_t selected = IsSelectedKind(kind);
    S4R_NO_TAIL_JUMP();
    return selected;
}

} /* namespace engine::economyai */
