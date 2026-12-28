/*
 * EcoGridArithmetic.cpp - the two helpers of EcoGridArithmetic.hpp. The thunks at the bottom keep each original entry's
 * calling convention and ret size; the bodies follow the listings.
 */
#include "msvc6.h"
#include "engine/economyai/support/EcoGridArithmetic.hpp"

namespace engine::economyai {

namespace {

/* Block number of a 16.16 position as the listing computes it: the high word, biased by 7 when negative (cdq; and edx,7),
 * then shifted right by 3. */
int32_t BlockOfPosition(int32_t position)
{
    int32_t cell = position >> 16;
    cell += (cell >> 31) & 7;
    return cell >> 3;
}

} /* namespace */

/* 0x1980A870 (stdcall, two arguments, ret 8; returns al):
 * a prefilter on the raw bits 3..15 of the two values (kept as in the listing: it can reject before the block compare),
 * then the blocks of both values are compared. */
bool EcoPositionsShareBlock(int32_t first, int32_t second)
{
    if (((first ^ second) & 0xFFF8) != 0)
        return false;
    return BlockOfPosition(first) == BlockOfPosition(second);
}

/* 0x1980A4C0 (stdcall, two arguments, ret 8; returns eax):
 * mov eax,[esp+4]; mov ecx,[esp+8]; lea eax,[eax+eax*4]; lea eax,[ecx+eax*2]; ret 8  =>  column + 10 * row */
int32_t EcoIndexInTenWideRows(int32_t row, int32_t column)
{
    return static_cast<int32_t>(static_cast<uint32_t>(column) + 10u * static_cast<uint32_t>(row));
}

/* 0x1980A870 thunk */
bool CC_STDCALL S4R_EcoGridArithmetic_PositionsShareBlock(int32_t first, int32_t second)
{
    const bool result = EcoPositionsShareBlock(first, second);
    /* not a tail call: a jump at the end would hide this entry's ret 8 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x1980A4C0 thunk */
int32_t CC_STDCALL S4R_EcoGridArithmetic_IndexInTenWideRows(int32_t row, int32_t column)
{
    const int32_t result = EcoIndexInTenWideRows(row, column);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
