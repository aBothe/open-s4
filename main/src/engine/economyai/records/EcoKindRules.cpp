/*
 * EcoKindRules.cpp - the free function of EconomyAI.dll on kind numbers (see EcoKindRules.hpp). No class owns it.
 * The thunk at the bottom keeps the calling convention and the ret N of the original entry.
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoKindRules.hpp"

namespace engine::economyai {

/* 0x19805EA0: mov eax,[esp+4]; cmp eax,0xB; je true; cmp eax,0x20; je true; cmp eax,0x25; je true; xor al,al; ret 4 */
uint8_t IsSelectedKind(int32_t kind)
{
    return (kind == 0xB || kind == 0x20 || kind == 0x25) ? 1 : 0;
}

/* ---- hook thunk ---- */

uint8_t CC_STDCALL S4R_EcoKindRules_IsSelectedKind(int32_t kind)
{
    const uint8_t selected = IsSelectedKind(kind);
    S4R_NO_TAIL_JUMP();
    return selected;
}

} /* namespace engine::economyai */
