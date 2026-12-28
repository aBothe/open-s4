/* game/ai/FillStepSpanFromTables.hpp - 0x505590 (FillStepSpanFromTables.cpp): thiscall with the out pointer in ecx, four stack
 * arguments, ret 0x10, returns eax = the out pointer. The name is a guess. */
#pragma once

#include "msvc6.h"

namespace game::ai {

/* 0x505590 (thiscall: out in ecx, four stack arguments; ret 0x10; returns out): out[0] = first, out[1] = second, out[2] = the word at
 * 0x66E5BE[min(radius, 0x4A)] (4-byte stride), out[3] = the word at 0x66E5BC[secondIndex]. Each dword stores a zero-extended word. */
uint32_t *CC_THISCALL S4R_FillStepSpanFromTables_505590(uint32_t *out, uint32_t first, uint32_t second, uint32_t secondIndex, uint32_t radius);

} // namespace game::ai
