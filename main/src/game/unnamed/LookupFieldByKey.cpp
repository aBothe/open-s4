/**
 * @file LookupFieldByKey.cpp
 * @brief game::unnamed::LookupFieldByKey (LookupFieldByKey.hpp): a sorted-list search whose result is a dword of a record.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/unnamed/LookupFieldByKey.hpp"

namespace {

using LowerBoundMethod = void *(CC_THISCALL *)(void *list, const uint32_t *keyPointer);
using RecordForKeyMethod = void *(CC_THISCALL *)(void *list, const uint32_t *keyPointer);
using StoreRecordMethod = void(CC_THISCALL *)(void *record, void **outSlot, const uint32_t *keyPointer);

const uintptr_t kLowerBoundAddress = EXE_ADDRESS(0x0048E520);
const uintptr_t kRecordForKeyAddress = EXE_ADDRESS(0x0048C370);
const uintptr_t kStoreRecordAddress = EXE_ADDRESS(0x0048D9C0);
constexpr uintptr_t kListOffset = 0x4;
constexpr uintptr_t kEndSentinelOffset = 0x8;
constexpr uintptr_t kNodeKeyOffset = 0xC;
constexpr uintptr_t kRecordDwordOffset = 0x10;

} /* namespace */

namespace game::unnamed {

uint32_t LookupFieldByKey(void *self, uint32_t key, uint32_t secondArgument)
{
    uint8_t *list = static_cast<uint8_t *>(self) + kListOffset;
    uint32_t keySlot = key; /* the argument slot the listing rewrites with the same value */
    uint8_t *node = static_cast<uint8_t *>(reinterpret_cast<LowerBoundMethod>(kLowerBoundAddress)(list, &keySlot));
    const uintptr_t endSentinel = *reinterpret_cast<const uintptr_t *>(static_cast<uint8_t *>(self) + kEndSentinelOffset);

    const bool nodeIsEnd = reinterpret_cast<uintptr_t>(node) == endSentinel;
    const bool keyBelowNode = !nodeIsEnd && static_cast<int32_t>(key) < static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(node + kNodeKeyOffset));
    if (nodeIsEnd || keyBelowNode) {
        return 0;
    }

    void *record = reinterpret_cast<RecordForKeyMethod>(kRecordForKeyAddress)(list, &keySlot);
    uint32_t outRecord = 0;
    /* the listing passes the second argument here (not the key), with a zero dword behind it */
    uint32_t secondSlot[2] = { secondArgument, 0 };
    reinterpret_cast<StoreRecordMethod>(kStoreRecordAddress)(record, reinterpret_cast<void **>(&outRecord), secondSlot);
    return *reinterpret_cast<const uint32_t *>(outRecord + kRecordDwordOffset);
}

} /* namespace game::unnamed */

uint32_t CC_THISCALL S4R_LookupFieldByKey_488750(void *self, uint32_t key, uint32_t secondArgument)
{
    const uint32_t result = game::unnamed::LookupFieldByKey(self, key, secondArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}
