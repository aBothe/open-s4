/* game/ai/FillStepSpanFromTables.hpp - 0x505590 (FillStepSpanFromTables.cpp): thiscall with the out pointer in ecx, four stack
 * arguments, ret 0x10, returns eax = the out pointer. The name is a guess. */
#pragma once

#include "msvc6.h"

namespace game::ai {

/* 0x505590 (thiscall: out in ecx, four stack arguments; ret 0x10; returns out): out[0] = a0, out[1] = a1, out[2] = the word at
 * 0x66E5BE[min(a3, 0x4A)] (4-byte stride), out[3] = the word at 0x66E5BC[a2]. Each dword stores a zero-extended word. */
uint32_t *CC_THISCALL S4R_FillStepSpanFromTables_505590(uint32_t *out, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3);

} // namespace game::ai
