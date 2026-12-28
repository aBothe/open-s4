/*
 * EcoKeyPairs.cpp - the pair copy of EconomyAI.dll (0x1980D910, see EcoKeyPairs.hpp). The loop follows the listing: the first key is
 * tested before anything else; then a pair is copied while the count is not reached, and the key of the pair after it decides whether
 * the loop goes on.
 */
#include "msvc6.h"
#include "engine/economyai/support/EcoKeyPairs.hpp"

namespace engine::economyai {

/* 0x1980D910 (stdcall, three arguments: the destination, the source pairs, the count; ret 0xC; no result) */
void CopyKeyPairsUntilZeroKey(int32_t *destination, const int32_t *source, int32_t count)
{
    __builtin_memset(destination, 0, static_cast<size_t>(static_cast<uint32_t>(count)) * 8u);

    if (source[0] == 0)
        return;

    int32_t index = 0;
    while (index < count) {
        destination[2 * index] = source[2 * index];
        destination[2 * index + 1] = source[2 * index + 1];
        const int32_t nextKey = source[2 * (index + 1)];
        ++index;
        if (nextKey == 0)
            break;
    }
}

/* hook thunk: the calling convention and the stack cleanup of the original; S4R_NO_TAIL_JUMP keeps the ret visible */
void CC_STDCALL S4R_CopyKeyPairsUntilZeroKey(int32_t *destination, const int32_t *source, int32_t count)
{
    CopyKeyPairsUntilZeroKey(destination, source, count);
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */
