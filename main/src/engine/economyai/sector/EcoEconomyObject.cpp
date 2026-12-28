/*
 * EcoEconomyObject.cpp - the constructor (0x19807AE0) and the destructor body (0x19807B00) of EcoEconomyObject, with their thunks.
 */
#include "msvc6.h"
#include "engine/economyai/sector/EcoEconomyObject.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

/* 0x19807AE0 (thiscall on the new object, one argument: the storage; ret 4; returns the object in eax):
 *   mov eax,ecx; mov ecx,[esp+4]; mov [eax+0x320],0; mov [eax+0x324],ecx; ret 4 */
EcoEconomyObject *EcoEconomyObject::Construct(EcoSectorStorage *storage)
{
    entryCount = 0;
    storageAt324 = storage;
    return this;
}

/* 0x19807B00 (thiscall, no arguments; ret 0): a single ret. */
void EcoEconomyObject::DestructorBody()
{
}

namespace {

/* 0x1980DB90 (LimitForCode: thiscall on the storage, one argument, the code; ret 4; returns eax). */
using StorageLimitForCodeFn = int32_t(CC_THISCALL *)(void *storage, int32_t code);

/* Slot 38 of the evaluator's vtable (VFUNC index 38 = the original offset 0x98): stdcall with the evaluator and one key;
 * returns eax. The name is not known. */
using EvaluatorStdcallIntOneFn = int32_t(CC_STDCALL *)(void *evaluator, int32_t key);

int32_t LimitForCode(EcoSectorStorage *storage, int32_t code)
{
    return reinterpret_cast<StorageLimitForCodeFn>(static_cast<uintptr_t>(0x1980DB90u))(storage, code);
}

/* 1 when the count of kind 2 records for the key is at most one; the test the listing makes in case 2 and case 8. */
bool CountAtMostOne(EcoSectorStorage *storage, int32_t key)
{
    return storage->CountKind2ByKey54WhenKey30IsThree(key) <= 1;
}

} /* namespace */

/* 0x19807C50 (thiscall, one argument: the code; ret 4; returns eax). Jump table of 11 cases at 0x19807DB0 (the code is the index;
 * codes above 10 return 1). Case 0 returns 0 and case 1 returns 1. The other cases, in the listing's order:
 *   2: CountKind2(3) <= 1 gives 1, else CountKind2(4) <= 1 gives 1, else 0.
 *   3: CountKind2(0x18) > 0 gives 0.   4: CountKind2(0x13) > 0 gives 0.
 *   5: Limit(0x11) > 0 gives 0.        6: Limit(0x0F) > 0 gives 0.       7: Limit(0x10) > 0 gives 0.
 *   8: evaluator slot 38 with 0x2D > 0 gives 0; else CountKind2(0x2C) > 0 gives 0; else 1.
 *   9: by the storage's kind (+0x18): kind 2 and CountKind2(0x25) > 0, kind 0 and CountKind2(0x23) > 0, kind 1 and
 *      CountKind2(0x27) > 0, or kind 4 and CountKind2(0x51) > 0 gives 0; else 1.
 *  10: Limit(0x2C) > 0 and Limit(0x2B) > 0 give 0; else 1. */
int32_t EcoEconomyObject::CheckCode(int32_t code)
{
    if (static_cast<uint32_t>(code) > 10u)
        return 1;
    EcoSectorStorage *storage = storageAt324;
    switch (code) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        if (CountAtMostOne(storage, 3))
            return 1;
        return CountAtMostOne(storage, 4) ? 1 : 0;
    case 3:
        return storage->CountKind2ByKey54WhenKey30IsThree(0x18) > 0 ? 0 : 1;
    case 4:
        return storage->CountKind2ByKey54WhenKey30IsThree(0x13) > 0 ? 0 : 1;
    case 5:
        return LimitForCode(storage, 0x11) > 0 ? 0 : 1;
    case 6:
        return LimitForCode(storage, 0x0F) > 0 ? 0 : 1;
    case 7:
        return LimitForCode(storage, 0x10) > 0 ? 0 : 1;
    case 8: {
        void *evaluator = storage->parent->evaluatorObject;
        if (reinterpret_cast<EvaluatorStdcallIntOneFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 38)))(evaluator, 0x2D) > 0)
            return 0;
        return storage->CountKind2ByKey54WhenKey30IsThree(0x2C) > 0 ? 0 : 1;
    }
    case 9: {
        const int32_t kind = storage->kind;
        if (kind == 2 && storage->CountKind2ByKey54WhenKey30IsThree(0x25) > 0)
            return 0;
        if (kind == 0 && storage->CountKind2ByKey54WhenKey30IsThree(0x23) > 0)
            return 0;
        if (kind == 1 && storage->CountKind2ByKey54WhenKey30IsThree(0x27) > 0)
            return 0;
        if (kind == 4 && storage->CountKind2ByKey54WhenKey30IsThree(0x51) > 0)
            return 0;
        return 1;
    }
    default:
        /* case 10 */
        if (LimitForCode(storage, 0x2C) > 0 && LimitForCode(storage, 0x2B) > 0)
            return 0;
        return 1;
    }
}

/* 0x19807DE0 (thiscall, one argument; ret 4; returns 0): xor eax,eax; ret 4. */
int32_t EcoEconomyObject::ReturnsZeroForArgument(int32_t argument)
{
    (void)argument;
    return 0;
}

/* 0x19807BC0 (thiscall, four arguments: key1, key2, flag (a byte), threshold; ret 0x10; returns eax). Walks the entries; an entry
 * matches when its key1, key2 and flag equal the arguments. For a match with threshold > entry.threshold, when
 * CheckCode(entry.value) is 0 the result becomes entry.resultWhenChecked (later matches can replace it). A match with
 * threshold < entry.limit calls ReturnsZeroForArgument(entry.valueB); when that gives 1 the lookup returns 0 at once (the stub
 * always gives 0, so this does not happen today). */
int32_t EcoEconomyObject::FindEntryResult(int32_t key1, int32_t key2, uint8_t flag, int32_t threshold)
{
    int32_t result = 0;
    for (int32_t index = 0; index < entryCount; ++index) {
        Entry &entry = EntryAt(index);
        if (entry.key1 != key1 || entry.key2 != key2 || entry.flag != flag)
            continue;
        if (threshold > entry.threshold && CheckCode(entry.value) == 0)
            result = entry.resultWhenChecked;
        if (threshold >= entry.limit)
            continue;
        if (ReturnsZeroForArgument(entry.valueB) - 1 == 0)
            return 0;
    }
    return result;
}

/* 0x19807B10 (thiscall, nine arguments; ret 0x24; returns al = 1). The loop walks the entries while it counts; an entry matching the
 * first four arguments (key1, key2, flag, key4) is dropped from the count and remembered as the insert position (the count is
 * then reduced, and the walk ends at the new count). The new entry is written at the position (the old count when nothing
 * matched) and the count goes up by one. */
bool EcoEconomyObject::AddOrReplaceEntry(int32_t key1, int32_t key2, uint8_t flag, int32_t key4, int32_t resultWhenChecked,
                                         int32_t threshold, int32_t value, int32_t limit, int32_t valueB)
{
    int32_t insertIndex = entryCount;
    if (entryCount > 0) {
        int32_t index = 0;
        do {
            const Entry &entry = EntryAt(index);
            if (entry.key1 == key1 && entry.key2 == key2 && entry.flag == flag && entry.key4 == key4) {
                entryCount -= 1;
                insertIndex = index;
            }
            ++index;
        } while (index < entryCount);
    }

    Entry &target = EntryAt(insertIndex);
    target.key1 = key1;
    target.key2 = key2;
    target.flag = flag;
    target.key4 = key4;
    target.resultWhenChecked = resultWhenChecked;
    target.threshold = threshold;
    target.value = value;
    target.limit = limit;
    target.valueB = valueB;
    entryCount += 1;
    return true;
}

/* ---- thunks: original calling convention and ret N ---- */

int32_t CC_THISCALL S4R_EcoEconomyObject_CheckCode(EcoEconomyObject *self, int32_t code)
{
    const int32_t result = self->CheckCode(code);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoEconomyObject_ReturnsZeroForArgument(EcoEconomyObject *self, int32_t argument)
{
    const int32_t result = self->ReturnsZeroForArgument(argument);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoEconomyObject_AddOrReplaceEntry(EcoEconomyObject *self, int32_t key1, int32_t key2, uint8_t flag,
                                                     int32_t key4, int32_t resultWhenChecked, int32_t threshold, int32_t value,
                                                     int32_t limit, int32_t valueB)
{
    const bool result = self->AddOrReplaceEntry(key1, key2, flag, key4, resultWhenChecked, threshold, value, limit, valueB);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoEconomyObject_FindEntryResult(EcoEconomyObject *self, int32_t key1, int32_t key2, uint8_t flag,
                                                         int32_t threshold)
{
    const int32_t result = self->FindEntryResult(key1, key2, flag, threshold);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoEconomyObject *CC_THISCALL S4R_EcoEconomyObject_Construct(EcoEconomyObject *self, EcoSectorStorage *storage)
{
    EcoEconomyObject *result = self->Construct(storage);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoEconomyObject_DestructorBody(EcoEconomyObject *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */
