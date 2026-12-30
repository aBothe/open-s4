/*
 * EcoPackedKeyList.cpp - the record of kind 6 of EconomyAI.dll (see EcoPackedKeyList.hpp). The constructor and Review are in
 * EcoPackedKeyList_Plan.cpp.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/records/EcoTransportJob.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/support/EcoPackedKeyList.hpp"

namespace engine::economyai {

namespace {

/* the record kinds and the products of the blocking test in IsNotBlockedBy */
constexpr int32_t kRecordKindSeven = 7;
constexpr int32_t kRecordKindNine = 9;
constexpr int32_t kBlockingProductFirst = 0x2E;
constexpr int32_t kBlockingProductSecond = 0x2F;

} /* namespace */

/* 0x198044E0 (thiscall, ret 0):
 *   mov [esi],0x19816158; edx = end; ecx = begin; the copy loop from end to begin is entered only when end != begin, and
 *   edx == end here, so it never runs; end = begin; call 0x19814822 (delete) with begin; begin, end, capacity end = 0;
 *   mov [esi],0x198160D0; ret */
EcoPackedKeyList::~EcoPackedKeyList()
{
    end = begin;
    EconomyDelete(begin);
    begin = nullptr;
    end = nullptr;
    capacityEnd = nullptr;
}

/* 0x19804670 (thiscall, ret 0): xor al,al; ret */
bool EcoPackedKeyList::Execute()
{
    return false;
}

/* 0x19804680 (thiscall, ret 0): mov al,1; ret */
bool EcoPackedKeyList::IsReadyToStart()
{
    return true;
}

/* 0x19804690 (thiscall, ret 0): mov al,1; ret */
bool EcoPackedKeyList::TryStart()
{
    return true;
}

/* 0x198046A0 (thiscall, two arguments, ret 8):
 *   key = (second argument << 16) + first argument (32-bit); when begin is null: false. Otherwise the count is (end - begin) / 4;
 *   the loop index is compared unsigned with the count (jae), and the first entry equal to the key gives true. */
bool EcoPackedKeyList::ContainsPackedKey(int32_t lowPart, int32_t highPart) const
{
    const uint32_t key = (static_cast<uint32_t>(highPart) << 16) + static_cast<uint32_t>(lowPart);
    if (begin == nullptr)
        return false;
    const uint32_t count = static_cast<uint32_t>(end - begin);
    for (uint32_t index = 0; index < count; ++index) {
        if (static_cast<uint32_t>(begin[index]) == key)
            return true;
    }
    return false;
}

/* 0x198046E0 (thiscall, one argument; ret 4; returns al) */
bool EcoPackedKeyList::IsNotBlockedBy(const EcoSectorRecord *other)
{
    unmappedWordAt2C = 0;
    for (EcoListNode *node = owner->records->First(); node != nullptr; node = node->next) {
        const EcoSectorRecord *const record = static_cast<const EcoSectorRecord *>(node);
        if (record->kind == kRecordKindSeven) {
            if (record->id != other->id)
                return false;
        } else if (record->kind == kRecordKindNine) {
            const int32_t productId = static_cast<const EcoTransportJob *>(record)->productId;
            if (productId == kBlockingProductFirst || productId == kBlockingProductSecond)
                return false;
        }
    }
    return true;
}

} /* namespace engine::economyai */
