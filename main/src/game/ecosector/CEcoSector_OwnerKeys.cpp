/**
 * @file CEcoSector_OwnerKeys.cpp
 * @brief CEcoSector: the (owner, key) pairs of the vector ownerKeyPairs
 * @details
 *   Hooks: `FindOwnerKeyEntry` (0x49B5F0, the search) and `RemoveOwnerKeyEntry` (0x49B2D0, the removal, which uses the search).
 *   ownerKeyPairs is an EcoVector of 8-byte pairs: the owner id (the first dword) and the key (the second). The removal copies the last
 *   pair over the found one and shrinks the vector by one pair (unordered removal).
 *   The original's EH frame is not involved (no try block in either function).
 *   Callers outside this class, still raw addresses: 0x49B0E2 (in 0x49B0D0, not rebuilt) calls 0x49B5F0 and tests for -1.
 *   The callers of 0x49B2D0 are the storage role (CStorageBuildingRole.cpp) and the trading role (CTradingBuildingRole.cpp).
 */
#include "msvc6.h"
#include "game/ecosector/CEcoSector.hpp"

namespace game::ecosector {

/* 0x49B5F0 (thiscall, two stack arguments: the owner and the key; ret 8; returns eax) */
int32_t CEcoSector::FindOwnerKeyEntry(uint32_t owner, uint32_t key)
{
    if (ownerKeyPairs.begin == 0)
        return -1;
    const uint32_t bytes = ownerKeyPairs.end - ownerKeyPairs.begin;
    if ((bytes & ~7u) == 0)
        return -1;

    /* the count is the signed pair count (the original's sar), compared unsigned as the original does */
    const uint32_t count = static_cast<uint32_t>(static_cast<int32_t>(bytes) >> 3);
    const uint32_t *const pairs = reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(ownerKeyPairs.begin));
    for (uint32_t i = 0; i < count; ++i) {
        if (pairs[2 * i] == owner && pairs[2 * i + 1] == key)
            return static_cast<int32_t>(i);
    }
    return -1;
}

/* 0x49B2D0 (thiscall, two stack arguments: the owner and the key; ret 8; returns al) */
bool CEcoSector::RemoveOwnerKeyEntry(uint32_t owner, uint32_t key)
{
    const int32_t index = FindOwnerKeyEntry(owner, key);
    if (index == -1)
        return false;

    /* the pair count (0 for a null begin, which the search above never gets past) */
    uint32_t count = 0;
    if (ownerKeyPairs.begin != 0)
        count = static_cast<uint32_t>(static_cast<int32_t>(ownerKeyPairs.end - ownerKeyPairs.begin) >> 3);
    uint32_t *const pairs = reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(ownerKeyPairs.begin));
    pairs[2 * static_cast<uint32_t>(index)] = pairs[2 * count - 2];
    pairs[2 * static_cast<uint32_t>(index) + 1] = pairs[2 * count - 1];
    ownerKeyPairs.end -= 8;
    return true;
}

} /* namespace game::ecosector */

/* the hook entries (thiscall; the stack cleanup of the original, ret 8) */
int32_t CC_THISCALL S4R_CEcoSector_FindOwnerKeyEntry(game::ecosector::CEcoSector *self, uint32_t owner, uint32_t key)
{
    const int32_t result = self->FindOwnerKeyEntry(owner, key);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint8_t CC_THISCALL S4R_CEcoSector_RemoveOwnerKeyEntry(game::ecosector::CEcoSector *self, uint32_t owner, uint32_t key)
{
    const uint8_t result = self->RemoveOwnerKeyEntry(owner, key) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}
