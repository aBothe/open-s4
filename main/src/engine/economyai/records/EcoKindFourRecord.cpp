/*
 * EcoKindFourRecord.cpp - the constructor, the countdown and the small slots of EcoKindFourRecord (see EcoKindFourRecord.hpp).
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoKindFourRecord.hpp"
#include "engine/economyai/sector/EcoEconomyObject.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* the record kind and subKind the constructor stores */
constexpr int32_t kKindFourRecordKind = 4;
constexpr int32_t kKindFourRecordSubKind = 2;

/* the state the constructor stores (the meaning is not known) */
constexpr int32_t kKindFourRecordFirstState = 1;

/* the countdown restarts at this value when it reaches 0 */
constexpr int32_t kKindFourCountdownRestart = 5;

} /* namespace */

/* 0x198059D0 (thiscall, two arguments; ret 8; returns this):
 *   base constructor; [esi]=0x198161AC; [esi+0x2C]=0; [esi+0x38]=0; [esi+0x3C]=0; [esi+0x10]=4; [esi+0x14]=2;
 *   [esi+0x34]=first; [esi+0x30]=1; [esi+0x40]=second */
EcoKindFourRecord::EcoKindFourRecord(int32_t firstArgumentValue, int32_t secondArgumentValue)
{
    keyTotal = 0;
    value38 = 0;
    countdown = 0;
    kind = kKindFourRecordKind;
    subKind = kKindFourRecordSubKind;
    firstArgument = firstArgumentValue;
    state = kKindFourRecordFirstState;
    secondArgument = secondArgumentValue;
}

/* 0x19805A50 (thiscall, no arguments; ret 0; returns al):
 *   ecx = --[esi+0x3C]; eax = ecx; if (eax > 0) return 0;
 *   [esi+0x3C] = 5; a = 0x19805E20([esi+0x34]); b = 0x19805DF0([esi+0x34]); return b > a (setg) */
bool EcoKindFourRecord::Review()
{
    countdown -= 1;
    if (countdown > 0)
        return false;
    countdown = kKindFourCountdownRestart;
    const int32_t first = StoreKeyTotal(firstArgument);
    const int32_t second = LookupKindEntry(firstArgument);
    return second > first;
}

/* 0x19805CC0 (thiscall, no arguments; ret 0; returns al = 1) */
bool EcoKindFourRecord::IsReadyToStart()
{
    return true;
}

/* 0x19805DF0 (thiscall, one argument; ret 4; returns eax): the threshold is slot 73 of the eco manager; the lookup is
 * 0x19807BC0 on the storage's economy object with (kind, key, 0, threshold) */
int32_t EcoKindFourRecord::LookupKindEntry(int32_t key)
{
    const uint32_t threshold = owner->parent->evaluatorObject->Slot73();
    return static_cast<EcoEconomyObject *>(owner->economyObject)->FindEntryResult(owner->kind, key, 0, threshold);
}

} /* namespace engine::economyai */
