/**
 * @file FourSlotKeyTable.cpp
 * @brief util::FourSlotKeyTable (FourSlotKeyTable.hpp): a key lookup in 4-slot buckets.
 */
#include "msvc6.h"
#include "util/FourSlotKeyTable.hpp"
#include "game/movement/ship/ShipBucketTable.hpp"

namespace util {

/* 0x5266D0 (cdecl, one argument: the key; plain ret; returns al). Listing: the bucket address is 0x9F90B4 + 16 * index (shl 4 wraps);
   four loop steps: equal -> true, zero -> false; after the fourth step false. */
bool FourSlotKeyTable::Contains(int32_t key)
{
    const uint32_t lowPart = static_cast<uint32_t>((key >> 4) & 0xFFF);
    const int32_t highPart = key >> 20;
    const uint32_t bucketIndex = lowPart + (static_cast<uint32_t>(highPart) << 6);
    const uintptr_t bucketAddress = reinterpret_cast<uintptr_t>(game::movement::ship::ShipBucketTable::Instance().buckets) + (static_cast<uintptr_t>(bucketIndex) << 4);

    for (uintptr_t slotIndex = 0; slotIndex < 4; ++slotIndex) {
        const int32_t slotKey = *reinterpret_cast<const int32_t *>(bucketAddress + slotIndex * 4);
        if (slotKey == key)
            return true;
        if (slotKey == 0)
            return false;
    }
    return false;
}

} /* namespace util */

bool CC_CDECL S4R_FourSlotKeyTable_Contains_5266D0(int32_t key)
{
    const bool found = util::FourSlotKeyTable::Contains(key);
    S4R_NO_TAIL_JUMP(); /* keeps the plain ret of this function */
    return found;
}
