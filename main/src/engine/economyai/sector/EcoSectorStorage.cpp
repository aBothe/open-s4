/*
 * EcoSectorStorage.cpp - the record list accessors, the record scans and the evaluation of EconomyAI.dll's storage object
 * (0x1980B680..0x1980C4CB). Each body follows the listing (branch by branch, the same order of compares and the same result
 * register). The thunks at the bottom keep the original calling convention and ret N. Callees outside this range are called
 * by address through the aliases below.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/sector/EcoPackedCellVector.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* 0x19802C30 (EcoNodeList::Append; thiscall, one argument: the node; ret 4; returns 1): appends the node to the list */
using NodeListAppendFn = int32_t(CC_THISCALL *)(void *list, void *node);

/* 0x19802C20 (jumps to 0x19802E40, EcoNodeList::Clear; thiscall, no arguments; ret 0): empties the list */
using NodeListClearFn = void(CC_THISCALL *)(void *list);

/* 0x198046A0 (thiscall, two arguments, ret 8; eax is returned as it is): the callee of ForwardToKind6Record. Its meaning is
 * not known; the kind 6 record is its ecx. */
using KindSixRecordCalleeFn = uint32_t(CC_THISCALL *)(void *record, int32_t first, int32_t second);

/* 0x19807B00 (thiscall, no arguments; ret 0): the body of the economy object's destructor (empty) */
using EconomyObjectDestroyFn = void(CC_THISCALL *)(void *economyObject);

/* Slot 13 of the evaluator's vtable (VFUNC index 13 = the original offset +0x34), stdcall with four arguments (the object,
 * the record's key, and two out pointers; the callee cleans the stack, ret 0x10). */
using EvaluatorSlotFn = void(CC_STDCALL *)(void *evaluator, int32_t key, uint32_t *secondOut, uint32_t *firstOut);

/* 0x1980DB90 (thiscall, one argument: the code; ret 4; returns eax): the limit of a code (the meaning is not known; the
 * name is a guess from its use in CountForCodeWithinLimit) */
using LimitForCodeFn = int32_t(CC_THISCALL *)(void *self, int32_t code);

/* The kind values that CountForCode tests (the number is the value of EcoSectorStorage::kind). */
constexpr int32_t kStorageKindZero = 0;
constexpr int32_t kStorageKindOne = 1;
constexpr int32_t kStorageKindTwo = 2;
constexpr int32_t kStorageKindFour = 4;

/* The parent's slot 3 (VFUNC index 3 = the original offset +0x0C), stdcall with the object as its only argument; the result
 * is read in al. */
using ParentSlotThreeFn = uint8_t(CC_STDCALL *)(void *parent);

/* 0x19807B10 (thiscall on the economy object, nine int32 arguments, ret 0x24; no result) */
using BuildEconomySlotFn = void(CC_THISCALL *)(void *economyObject, int32_t arg1, int32_t arg2, int32_t arg3, int32_t arg4,
                                               int32_t arg5, int32_t arg6, int32_t arg7, int32_t arg8, int32_t arg9);

/* 0x19807AE0 (thiscall on the new economy object, one argument: the storage object; ret 4; returns the object) */
using EconomyObjectInitFn = void *(CC_THISCALL *)(void *economyObject, void *owner);

/* 0x1980AAD0 (thiscall, no arguments; ret 0; meaning not known) */
using StorageSetupFn = void(CC_THISCALL *)(void *self);

/* 0x19805180 (thiscall on a vector, two arguments: first, last; ret 8): erase of the range */
using VectorEraseRangeFn = void(CC_THISCALL *)(void *vector, int32_t *first, int32_t *last);

/* 0x19810180 (thiscall on a vector, three arguments: position, count, value pointer; ret 0xC): insert of count copies */
using VectorInsertFillFn = void(CC_THISCALL *)(void *vector, int32_t *position, uint32_t count, const int32_t *value);

/* 0x19809C00 (thiscall, two arguments: first, second; ret 8; returns the classification) */
using CellPairCollectFn = int32_t(CC_THISCALL *)(void *self, int32_t key, int32_t *pairs); /* 0x1980DAD0 */
using ObjectConstructFn = void *(CC_THISCALL *)(void *self);            /* 0x198142D0: no arguments, returns self */
using VoidThisNoArgumentFn = void(CC_THISCALL *)(void *self);         /* 0x198144B0 */
using ByteThisNoArgumentFn = uint8_t(CC_THISCALL *)(void *self);      /* 0x1980FD10: no arguments, returns a bool in al */
using ListRemoveRecordFn = void(CC_THISCALL *)(void *list, void *record); /* 0x19802E30 */
using ClassifyFn = int32_t(CC_THISCALL *)(void *self, int32_t first, int32_t second);

/* The parent's evaluator slots (the slot index is the original offset / 4; the meanings are not known). */
using EvaluatorSlotThirtyFn = void(CC_STDCALL *)(void *evaluator, int32_t value, int32_t *localOut, int32_t *firstOut); /* +0x78 */
using EvaluatorSlotThirtyOneFn = int32_t(CC_STDCALL *)(void *evaluator, int32_t value);                                /* +0x7C */
using EvaluatorSlotTwentyNineThiscallFn = int32_t(CC_THISCALL *)(void *evaluator, int32_t value);                      /* +0x128 */
using EvaluatorSlotThirtySevenThiscallFn = void(CC_THISCALL *)(void *evaluator, int32_t index, int32_t *firstOut,
                                                               int32_t *secondOut);                                    /* +0x12C */
using EvaluatorSlotIntFourFn = int32_t(CC_STDCALL *)(void *evaluator, int32_t result, int32_t first, int32_t second); /* +0xA4, +0xB0 */
using EvaluatorSlotBoolFourFn = bool(CC_STDCALL *)(void *evaluator, int32_t mode, int32_t second, int32_t first);     /* +0xF0 */
using EvaluatorSlotBoolThreeFn = bool(CC_STDCALL *)(void *evaluator, int32_t second, int32_t first);                  /* +0xC4 */

/* The evaluator slots of 0x1980BF40 that are not in the aliases above (the slot index is the original offset / 4). */
using EvaluatorSlotIntThreeFn = int32_t(CC_STDCALL *)(void *evaluator, int32_t first, int32_t second);   /* +0x104 */
using EvaluatorSlotVoidThreeFn = void(CC_STDCALL *)(void *evaluator, int32_t first, int32_t second, int32_t third); /* +0x74 */

/* 0x19809C00-style distance of the listing: with dx and dy, the Manhattan sum when their signs differ, else the larger
 * absolute value. */
int32_t PackedPointDistance(int32_t dx, int32_t dy)
{
    const int32_t absX = dx < 0 ? -dx : dx;
    const int32_t absY = dy < 0 ? -dy : dy;
    if ((dx ^ dy) < 0)
        return absX + absY;
    return absX < absY ? absY : absX;
}

/* 0x19802CC0 (EcoNodeList::FindByIndex; thiscall, one argument: the index; ret 4; returns the node or 0) */
using ListFindByIndexFn = void *(CC_THISCALL *)(void *list, int32_t index);

/* 0x19803600 (thiscall, one argument: the key; ret 4; returns al): tests the kind 3 record found by FindRecordByKind(3) */
using KindThreeRecordTestFn = uint8_t(CC_THISCALL *)(void *record, int32_t key);

/* The output buffer of CopyKind9Entries: the first entry starts 0x0C bytes into it (the header is not known). */
constexpr uintptr_t kOutputEntriesOffset = 0x0C;

/* The kinds the scans compare (the number is the value of EcoSectorRecord::kind). */
constexpr int32_t kKindTwo = 2;
constexpr int32_t kKindFour = 4;
constexpr int32_t kKindFive = 5;
constexpr int32_t kKindSix = 6;
constexpr int32_t kKindSeven = 7;
constexpr int32_t kKindNine = 9;

} /* namespace */

/* 0x1980B830 (thiscall, ret 0; returns the counter before it is incremented; eax is read by AddRecord). */
int32_t EcoSectorStorage::NextRecordId()
{
    const int32_t previous = nextRecordId;
    nextRecordId = previous + 1;
    return previous;
}

/* 0x1980B840 (thiscall, one argument: the record; ret 4; returns the record's id in eax):
 *   record->id = NextRecordId(); record->owner = this; AppendNode(this->records, record); return record->id.
 *   The call to 0x19802C30 passes the list object (this+4) as ecx and the record as its argument. */
int32_t EcoSectorStorage::AddRecord(EcoSectorRecord *record)
{
    record->id = NextRecordId();
    record->owner = this;
    reinterpret_cast<NodeListAppendFn>(0x19802C30u)(records, record);
    return record->id;
}

/* 0x1980B870 (thiscall, two arguments: the record, then the value; ret 8; returns eax of AddRecord):
 *   record->storedValue = value; return AddRecord(record);   (the record is pushed as the argument of 0x1980B840) */
int32_t EcoSectorStorage::AddRecordWithValue(EcoSectorRecord *record, int32_t value)
{
    record->storedValue = value;
    return AddRecord(record);
}

/* 0x1980B890 (thiscall, one argument; ret 4): walks the list from its head through next; the first node whose id matches
 * is returned, else 0. */
EcoSectorRecord *EcoSectorStorage::FindRecordById(int32_t id)
{
    EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->head);
    while (record != nullptr) {
        if (record->id == id)
            return record;
        record = reinterpret_cast<EcoSectorRecord *>(record->listNode.next);
    }
    return nullptr;
}

/* 0x1980B8B0 (thiscall, one argument; ret 4): as FindRecordById, but the compared field is the kind (+0x10). */
EcoSectorRecord *EcoSectorStorage::FindRecordByKind(int32_t kind)
{
    EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->head);
    while (record != nullptr) {
        if (record->kind == kind)
            return record;
        record = reinterpret_cast<EcoSectorRecord *>(record->listNode.next);
    }
    return nullptr;
}

/* 0x1980B8D0 (thiscall, one argument; ret 4): a record of kind 4 whose key34 is the argument; the kind is tested first,
 * then the key34 (+0x34). */
EcoSectorRecord *EcoSectorStorage::FindKind4ByKey34(int32_t key34)
{
    EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->head);
    while (record != nullptr) {
        if (record->kind == kKindFour && record->key34 == key34)
            return record;
        record = reinterpret_cast<EcoSectorRecord *>(record->listNode.next);
    }
    return nullptr;
}

/* 0x1980B900 (thiscall, one argument; ret 4): a record of kind 5 whose key2C is the argument. */
EcoSectorRecord *EcoSectorStorage::FindKind5ByKey2C(int32_t key2C)
{
    EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->head);
    while (record != nullptr) {
        if (record->kind == kKindFive && record->key2C == key2C)
            return record;
        record = reinterpret_cast<EcoSectorRecord *>(record->listNode.next);
    }
    return nullptr;
}

/* 0x1980B930 (thiscall, two arguments: key2C, key30; ret 8): a record that is not excluded (subKind 3 is skipped first),
 * of kind 2, with key2C and key30 equal to the two arguments. */
EcoSectorRecord *EcoSectorStorage::FindKind2ByKeys2CAnd30(int32_t key2C, int32_t key30)
{
    EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->head);
    while (record != nullptr) {
        if (record->subKind != EcoSectorRecord::kExcludedSubKind && record->kind == kKindTwo && record->key2C == key2C &&
            record->key30 == key30)
            return record;
        record = reinterpret_cast<EcoSectorRecord *>(record->listNode.next);
    }
    return nullptr;
}

/* 0x1980B970 (thiscall, one argument; ret 4): a record of kind 7 whose key58 is the argument. */
EcoSectorRecord *EcoSectorStorage::FindKind7ByKey58(int32_t key58)
{
    EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->head);
    while (record != nullptr) {
        if (record->kind == kKindSeven && record->key58 == key58)
            return record;
        record = reinterpret_cast<EcoSectorRecord *>(record->listNode.next);
    }
    return nullptr;
}

/* 0x1980B9A0 (thiscall, two arguments; ret 8):
 *   push 6; call FindRecordByKind (0x1980B8B0); push second; push first; ecx = result; call 0x198046A0 (ret 8).
 * The result of 0x198046A0 is returned in eax unchanged. A missing kind 6 record passes ecx = 0, as the original does. */
uint32_t EcoSectorStorage::ForwardToKind6Record(int32_t first, int32_t second)
{
    EcoSectorRecord *kindSixRecord = FindRecordByKind(kKindSix);
    return reinterpret_cast<KindSixRecordCalleeFn>(0x198046A0u)(kindSixRecord, first, second);
}

/* 0x1980B9C0 (thiscall, two arguments: key30, key34; ret 8): a record that is not excluded, of kind 9, with key30 and key34
 * equal to the two arguments. */
EcoSectorRecord *EcoSectorStorage::FindKind9ByKeys30And34(int32_t key30, int32_t key34)
{
    EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->head);
    while (record != nullptr) {
        if (record->subKind != EcoSectorRecord::kExcludedSubKind && record->kind == kKindNine && record->key30 == key30 &&
            record->key34 == key34)
            return record;
        record = reinterpret_cast<EcoSectorRecord *>(record->listNode.next);
    }
    return nullptr;
}

/* 0x1980BA00 (thiscall, one argument: the output buffer; ret 4; bool in al):
 *   The first free entry is found by scanning from entry 0 while the entry's key is not 0 (the loop of the listing counts
 *   the nonzero keys in front of it). Then each record that is not excluded and has kind 9 is copied into the next entry:
 *   key = key2C, key3C, key40, 0 at +0x0C, packedPoint44 at +0x14, and the key of the following entry is set to 0.
 *   The copy has no bounds check, as in the original. */
bool EcoSectorStorage::CopyKind9Entries(OutputEntry *entriesBase)
{
    OutputEntry *entries = reinterpret_cast<OutputEntry *>(reinterpret_cast<uint8_t *>(entriesBase) + kOutputEntriesOffset);

    uint32_t freeIndex = 0;
    if (entries[0].key != 0) {
        do {
            ++freeIndex;
        } while (entries[freeIndex].key != 0);
    }

    OutputEntry *slot = &entries[freeIndex];
    bool copied = false;
    EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->head);
    while (record != nullptr) {
        if (record->subKind != EcoSectorRecord::kExcludedSubKind && record->kind == kKindNine) {
            slot->key = record->key2C;
            slot->key3C = record->key3C;
            slot->key40 = record->key40;
            slot->zero0C = 0;
            slot->packedPoint14 = record->packedPoint44;
            slot[1].key = 0;
            ++slot;
            copied = true;
        }
        record = reinterpret_cast<EcoSectorRecord *>(record->listNode.next);
    }
    return copied;
}

/* 0x1980BA80 (thiscall, two arguments: x, then y; ret 8): a record of kind 9 whose packedPoint44 has the low 16 bits equal to
 * x (zero extended, compared with the full argument) and the high 16 bits (arithmetic shift) equal to y. Records
 * whose subKind is excluded are skipped (the listing tests it first). */
EcoSectorRecord *EcoSectorStorage::FindKind9ByPackedPoint(int32_t x, int32_t y)
{
    EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->head);
    while (record != nullptr) {
        if (record->subKind != EcoSectorRecord::kExcludedSubKind && record->kind == kKindNine) {
            const uint32_t packed = record->packedPoint44;
            const uint32_t lowPart = packed & 0xFFFFu;
            const int32_t highPart = static_cast<int32_t>(packed) >> 16;
            if (static_cast<int32_t>(lowPart) == x && highPart == y)
                return record;
        }
        record = reinterpret_cast<EcoSectorRecord *>(record->listNode.next);
    }
    return nullptr;
}

/* 0x1980C4B0 (thiscall, one argument: key54; ret 4): a record that is not excluded, of kind 2, with key54 equal to the
 * argument and isCollected equal to 0. The operator delete of 0 is called before the result is returned, as the original does. */
EcoSectorRecord *EcoSectorStorage::FindKind2ClearedByKey54(int32_t key54)
{
    EcoSectorRecord *found = nullptr;
    EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->head);
    while (record != nullptr) {
        if (record->subKind != EcoSectorRecord::kExcludedSubKind && record->kind == kKindTwo && record->key54 == key54 &&
            record->isCollected == 0) {
            found = record;
            break;
        }
        record = reinterpret_cast<EcoSectorRecord *>(record->listNode.next);
    }
    EconomyDelete(nullptr);
    return found;
}

/* 0x1980C480 (thiscall, ret 0): every record of kind 2 that is not excluded gets isCollected = 0; then operator delete of 0. */
void EcoSectorStorage::ClearKind2Flags()
{
    EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->head);
    while (record != nullptr) {
        if (record->subKind != EcoSectorRecord::kExcludedSubKind && record->kind == kKindTwo)
            record->isCollected = 0;
        record = reinterpret_cast<EcoSectorRecord *>(record->listNode.next);
    }
    EconomyDelete(nullptr);
}

/* 0x1980BAD0 (thiscall, one argument: the code; ret 4; returns eax). The listing's switch takes index = code - 2 (unsigned,
 * the range 0..0x17 only), and the cases are: index 0 (code 2), 3 (code 5), 5 (code 7), 9 (code 11), 12 (code 14), 0x17
 * (code 25); the other codes return 0. */
int32_t EcoSectorStorage::CountForCode(int32_t code)
{
    const uint32_t index = static_cast<uint32_t>(code) - 2u;
    if (index > 0x17u)
        return 0;
    switch (code) {
    case 2: { /* 0x1980BB0E: LimitForCode(1) / 2 + 1 (signed) */
        const int32_t limit = reinterpret_cast<LimitForCodeFn>(0x1980DB90u)(this, 1);
        return limit / 2 + 1;
    }
    case 5: { /* 0x1980BB26: four limits, summed, / 2 + 1 */
        const int32_t first = reinterpret_cast<LimitForCodeFn>(0x1980DB90u)(this, 0x27);
        const int32_t second = reinterpret_cast<LimitForCodeFn>(0x1980DB90u)(this, 0x25);
        const int32_t third = reinterpret_cast<LimitForCodeFn>(0x1980DB90u)(this, 0xC);
        const int32_t fourth = reinterpret_cast<LimitForCodeFn>(0x1980DB90u)(this, 0xA);
        const int32_t total = first + second + third + fourth;
        return total / 2 + 1;
    }
    case 7: { /* 0x1980BAF5: bit 4 of the parent's slot 3 result, as 2 or 0 */
        void *parent = this->parent;
        const uint8_t parentResult = reinterpret_cast<ParentSlotThreeFn>(reinterpret_cast<uintptr_t>(VFUNC(parent, 3)))(parent);
        return static_cast<int32_t>(parentResult & 0x10u) >> 3;
    }
    case 11: { /* 0x1980BB61: LimitForCode(12) + LimitForCode(9) + 1 */
        const int32_t first = reinterpret_cast<LimitForCodeFn>(0x1980DB90u)(this, 0xC);
        const int32_t second = reinterpret_cast<LimitForCodeFn>(0x1980DB90u)(this, 9);
        return first + second + 1;
    }
    case 14: { /* 0x1980BB80: needs bit 4 of the parent's slot 3 result; then by kind */
        void *parent = this->parent;
        const uint8_t parentResult = reinterpret_cast<ParentSlotThreeFn>(reinterpret_cast<uintptr_t>(VFUNC(parent, 3)))(parent);
        if ((parentResult & 0x10u) == 0)
            return 0;
        if (kind == kStorageKindTwo)
            return 2;
        if (kind == kStorageKindZero || kind == kStorageKindOne || kind == kStorageKindFour)
            return 1;
        return 0;
    }
    case 25: { /* 0x1980BBC1: 2 when kind is 1 */
        return kind == kStorageKindOne ? 2 : 0;
    }
    default:
        return 0;
    }
}

/* 0x1980BC10 (thiscall, one argument; ret 4; bool in al): LimitForCode is called first, then CountForCode; the result is
 * CountForCode <= LimitForCode (signed). */
bool EcoSectorStorage::CountForCodeWithinLimit(int32_t code)
{
    const int32_t limit = reinterpret_cast<LimitForCodeFn>(0x1980DB90u)(this, code);
    const int32_t count = CountForCode(code);
    return count <= limit;
}

namespace {

/* The distance of the listing (0x1980C950): with dx = x - node x (low 16 bits) and dy = y - node y (high 16 bits, signed),
 * the Manhattan sum |dx| + |dy| when dx and dy have different signs, else max(|dx|, |dy|). */
int32_t NearestDistanceToPackedPoint(const EcoSectorRecord &record, int32_t x, int32_t y)
{
    const uint32_t packed = record.packedPoint44;
    const int32_t nodeX = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t nodeY = static_cast<int32_t>(packed) >> 16;
    const int32_t dx = x - nodeX;
    const int32_t dy = y - nodeY;
    const int32_t absX = dx < 0 ? -dx : dx;
    const int32_t absY = dy < 0 ? -dy : dy;
    if ((dx ^ dy) < 0)
        return absX + absY;
    return absX < absY ? absY : absX;
}

} /* namespace */

/* 0x1980C950 (thiscall, four arguments; ret 0x10; bool in al):
 *   *best = 0; for (i = 0; i < records->count; ++i) { node = FindByIndex(i); if (node->subKind == 3) continue;
 *     if ((node->kind == 2 && node->key54 == key) || (node->kind == 9 && node->key2C == key)) {
 *       d = NearestDistanceToPackedPoint(node, x, y);
 *       if ((d < *best || *best == 0) && d != 0) *best = d; } }
 *   return *best > 0.
 * The count is read again at each step (the listing reloads [list + 4]). */
bool EcoSectorStorage::UpdateNearestDistance(int32_t key, int32_t x, int32_t y, int32_t *best)
{
    *best = 0;
    if (records->count > 0) {
        int32_t index = 0;
        do {
            EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(
                reinterpret_cast<ListFindByIndexFn>(0x19802CC0u)(records, index));
            if (record->subKind != EcoSectorRecord::kExcludedSubKind) {
                const bool kindTwoMatch = record->kind == kKindTwo && record->key54 == key;
                const bool kindNineMatch = record->kind == kKindNine && record->key2C == key;
                if (kindTwoMatch || kindNineMatch) {
                    const int32_t distance = NearestDistanceToPackedPoint(*record, x, y);
                    if ((distance < *best || *best == 0) && distance != 0)
                        *best = distance;
                }
            }
            ++index;
        } while (index < records->count);
    }
    return *best > 0;
}

/* 0x1980CC50 (thiscall, five arguments; ret 0x14; bool in al): the first argument is not read.
 *   local = 0; if (UpdateNearestDistance(key, x, y, &local) && local < limit) return true;
 *   return 0x19803600(FindRecordByKind(3), key) != 0;
 * The pushes of the listing are key, x, y, &local, so the callee's first argument is key. */
bool EcoSectorStorage::NearRecordWithinLimit(int32_t unusedFirst, int32_t key, int32_t x, int32_t y, int32_t limit)
{
    (void)unusedFirst;
    int32_t nearest = 0;
    if (UpdateNearestDistance(key, x, y, &nearest) && nearest < limit)
        return true;
    EcoSectorRecord *kindThreeRecord = FindRecordByKind(3);
    return reinterpret_cast<KindThreeRecordTestFn>(0x19803600u)(kindThreeRecord, key) != 0;
}

void EcoSectorStorage::BuildEconomySlot(int32_t arg1, int32_t arg2, int32_t arg3, int32_t arg4, int32_t arg5, int32_t arg6,
                                         int32_t arg7, int32_t arg8, int32_t arg9)
{
    reinterpret_cast<BuildEconomySlotFn>(0x19807B10u)(economyObject, arg1, arg2, arg3, arg4, arg5, arg6, arg7, arg8, arg9);
}

/* 0x1980CA80 (thiscall, two arguments; ret 8; returns the count): see the header. The listing's copy loop before the erase
 * runs over [end, end) and does nothing, so it is not written. The EconomyDelete(0) at the end is the release of a null
 * temporary and is written as EconomyDelete(nullptr). */
int32_t EcoSectorStorage::CollectCellsAroundKind2(int32_t key, EcoPackedCellVector *cells)
{
    reinterpret_cast<VectorEraseRangeFn>(0x19805180u)(cells, cells->begin, cells->end);
    cells->end = cells->begin;

    int32_t count = 0;
    for (int32_t index = 0; index < records->count; ++index) {
        EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(
            reinterpret_cast<ListFindByIndexFn>(0x19802CC0u)(records, index));
        if (record->subKind == EcoSectorRecord::kExcludedSubKind || record->kind != kKindTwo || record->key54 != key)
            continue;

        const int32_t packedValue = static_cast<int32_t>(record->packedPoint44);
        const int32_t xCell = (packedValue >> 4) & 0xFFF;
        const int32_t yValue = packedValue >> 16;
        const int32_t yCell = (yValue + (yValue < 0 ? 0xF : 0)) >> 4;
        for (int32_t xi = xCell - 2; xi < xCell + 2; ++xi) {
            for (int32_t yi = yCell - 2; yi < yCell + 2; ++yi) {
                const int32_t cell = static_cast<int32_t>(static_cast<uint32_t>(yi) << 16) + xi;
                reinterpret_cast<VectorInsertFillFn>(0x19810180u)(cells, cells->end, 1u, &cell);
            }
        }
        ++count;
    }
    EconomyDelete(nullptr);
    return count;
}

/* 0x1980BC40 (thiscall, two arguments; ret 8). The listing's local for the callee's out value is the saved ecx slot; it is
 * written by the callee, so it starts at 0 here. The first argument is copied because the callee writes it back. */
int32_t EcoSectorStorage::ClassifyAtCell(int32_t firstArgument, int32_t secondArgument)
{
    int32_t first = firstArgument;
    int32_t local = 0;
    void *evaluator = parent->evaluatorObject;
    reinterpret_cast<EvaluatorSlotThirtyFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 30)))(evaluator, first, &local, &first);

    const int32_t localRounded = (local + (local < 0 ? 0xF : 0)) >> 4;
    const int32_t firstRounded = (first + (first < 0 ? 0xF : 0)) >> 4;
    const int32_t result = reinterpret_cast<ClassifyFn>(0x19809C00u)(
        reinterpret_cast<void *>(static_cast<uintptr_t>(parentSecondDword)), secondArgument, kind);

    if (result == -6 || result == -3 || result == -2)
        return CountMatchingCells(secondArgument, local, first);
    if (result == 0 || result == 16 || result == 32 || result == 80)
        return reinterpret_cast<EvaluatorSlotIntFourFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 41)))(
            evaluator, result, localRounded, firstRounded);
    if (result == 96 || result == 112)
        return reinterpret_cast<EvaluatorSlotIntFourFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 44)))(
            evaluator, result, localRounded, firstRounded);
    return 0;
}

/* 0x1980BD90 (thiscall, three arguments; ret 0xC). The listing's three arguments are (first, second, third) here; the two
 * out values of slot 75 are cellA (the third argument added) and cellB (the second argument added). */
int32_t EcoSectorStorage::CountMatchingCells(int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument)
{
    const int32_t secondRounded = (secondArgument + (secondArgument < 0 ? 0xF : 0)) >> 4;
    const int32_t thirdRounded = (thirdArgument + (thirdArgument < 0 ? 0xF : 0)) >> 4;
    void *evaluator = parent->evaluatorObject;
    const int32_t localA = reinterpret_cast<EvaluatorSlotThirtyOneFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 31)))(
        evaluator, firstArgument);
    const int32_t result = reinterpret_cast<ClassifyFn>(0x19809C00u)(
        reinterpret_cast<void *>(static_cast<uintptr_t>(parentSecondDword)), firstArgument, kind);

    if (result == -6) {
        const int32_t n = reinterpret_cast<EvaluatorSlotTwentyNineThiscallFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 74)))(
            evaluator, 0x14);
        int32_t count = 0;
        for (int32_t index = 0; index < n; ++index) {
            int32_t cellA = 0;
            int32_t cellB = 0;
            reinterpret_cast<EvaluatorSlotThirtySevenThiscallFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 75)))(
                evaluator, index, &cellB, &cellA);
            const bool matched = reinterpret_cast<EvaluatorSlotBoolFourFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 60)))(
                evaluator, 5, cellB + secondArgument, cellA + thirdArgument);
            if (matched)
                ++count;
        }
        return count;
    }
    if (result <= -4 || result > -2)
        return reinterpret_cast<EvaluatorSlotIntFourFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 44)))(
            evaluator, result, secondRounded, thirdRounded);

    int32_t count = 0;
    const int32_t n = reinterpret_cast<EvaluatorSlotTwentyNineThiscallFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 74)))(
        evaluator, localA);
    for (int32_t index = 0; index < n; ++index) {
        int32_t cellA = 0;
        int32_t cellB = 0;
        reinterpret_cast<EvaluatorSlotThirtySevenThiscallFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 75)))(
            evaluator, index, &cellB, &cellA);
        const bool matched = reinterpret_cast<EvaluatorSlotBoolFourFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 60)))(
            evaluator, 2, cellB + secondArgument, cellA + thirdArgument);
        if (matched && reinterpret_cast<EvaluatorSlotBoolThreeFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 49)))(
                           evaluator, cellB + secondArgument, cellA + thirdArgument))
            ++count;
    }
    return count;
}

/* 0x1980BF40 (thiscall, four arguments; ret 0x10; bool in al). See the header. The listing's flag byte is set to 0 only when
 * the start value is not 0; when it is 0 and no cell is kept, the flag is read uninitialised, and this port uses false. */
bool EcoSectorStorage::UpdateBestCell(int32_t firstArgument, int32_t secondArgument, int32_t unusedThird, int32_t unusedFourth)
{
    (void)unusedThird;
    (void)unusedFourth;
    void *evaluator = parent->evaluatorObject;

    uint32_t secondOutUnsigned13 = 0;
    uint32_t firstOutUnsigned13 = 0;
    reinterpret_cast<EvaluatorSlotFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 13)))(evaluator, firstArgument, &secondOutUnsigned13,
                                                                                        &firstOutUnsigned13);
    const int32_t secondOut13 = static_cast<int32_t>(secondOutUnsigned13);
    const int32_t firstOut13 = static_cast<int32_t>(firstOutUnsigned13);
    /* the packed point P of the listing: high 16 bits firstOut13, low 16 bits secondOut13 (added, not or-ed) */
    const int32_t packedPoint = static_cast<int32_t>(static_cast<uint32_t>(firstOut13) << 16) + secondOut13;
    const int32_t rangeKind = reinterpret_cast<ClassifyFn>(0x19809C00u)(
        reinterpret_cast<void *>(static_cast<uintptr_t>(parentSecondDword)), secondArgument, kind);
    const int32_t best0 = ClassifyAtCell(firstArgument, secondArgument);
    int32_t localOut30 = 0;
    int32_t firstOut30 = 0;
    reinterpret_cast<EvaluatorSlotThirtyFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 30)))(evaluator, firstArgument, &localOut30,
                                                                                            &firstOut30);

    bool keptAny = false;
    int32_t cellX = 0;
    int32_t cellY = 0;
    if (best0 != 0) {
        cellX = localOut30;
        cellY = firstOut30;
    }
    int32_t best = best0;
    int32_t value = 0;

    const int32_t columnFrom = (secondOut13 + (secondOut13 < 0 ? 0xF : 0)) >> 4;
    const int32_t rowFrom = (firstOut13 + (firstOut13 < 0 ? 0xF : 0)) >> 4;
    for (int32_t x = columnFrom - 1; x <= columnFrom + 1; ++x) {
        for (int32_t y = rowFrom - 1; y <= rowFrom + 1; ++y) {
            const int32_t centreX = x * 16 + 8;
            const int32_t centreY = y * 16 + 8;
            switch (rangeKind) {
            case -6:
                value = reinterpret_cast<EvaluatorSlotIntFourFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 61)))(evaluator, 2, x, y);
                break;
            case -3:
                value = reinterpret_cast<EvaluatorSlotIntFourFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 61)))(evaluator, 5, x, y);
                break;
            case -2:
                value = reinterpret_cast<EvaluatorSlotIntFourFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 61)))(evaluator, 6, x, y);
                break;
            case -1:
                if (secondArgument == 5) {
                    if (reinterpret_cast<EvaluatorSlotBoolThreeFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 58)))(evaluator, x, y))
                        value = 500;
                    if (reinterpret_cast<EvaluatorSlotBoolThreeFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 57)))(evaluator, x, y))
                        value = 1000;
                    const int32_t point = reinterpret_cast<EvaluatorSlotIntThreeFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 65)))(
                        evaluator, x, y);
                    const int32_t dx = (packedPoint & 0xFFFF) - (point & 0xFFFF);
                    const int32_t dy = (packedPoint >> 16) - (point >> 16);
                    value -= PackedPointDistance(dx, dy);
                }
                break;
            case 0:
                if ((ForwardToKind6Record(x, y) & 0xFFu) != 0 ||
                    reinterpret_cast<EvaluatorSlotBoolThreeFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 57)))(evaluator, x, y))
                    value = reinterpret_cast<EvaluatorSlotIntFourFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 41)))(evaluator, rangeKind, x, y);
                break;
            case 16:
            case 32:
            case 80:
                value = reinterpret_cast<EvaluatorSlotIntFourFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 41)))(evaluator, rangeKind, x, y);
                break;
            case 96:
            case 112:
                value = reinterpret_cast<EvaluatorSlotIntFourFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 44)))(evaluator, rangeKind, x, y);
                break;
            default:
                break;
            }

            if (value > best) {
                best = value;
                cellX = centreX;
                cellY = centreY;
                if (secondArgument == 5) {
                    const int32_t point = reinterpret_cast<EvaluatorSlotIntThreeFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 65)))(
                        evaluator, x, y);
                    cellX = point & 0xFFFF;
                    cellY = point >> 16;
                }
                keptAny = true;
            }
        }
    }

    if (keptAny)
        reinterpret_cast<EvaluatorSlotVoidThreeFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 29)))(evaluator, firstArgument, cellX,
                                                                                                    cellY);
    return keptAny;
}

/* Appends one (key2C, key30) pair. The listing's in-place path writes at the end when the capacity allows one more element;
 * otherwise the vector moves to a new block of size + max(size, 1) elements, copies the old elements and appends. */
void EcoSectorStorage::AppendRecordPair(EcoPackedCellVector *pairs, int32_t key2C, int32_t key30)
{
    if (pairs->capacityEnd - pairs->end >= 2) {
        pairs->end[0] = key2C;
        pairs->end[1] = key30;
        pairs->end += 2;
        return;
    }
    const int32_t size = static_cast<int32_t>(pairs->end - pairs->begin) / 2;
    const int32_t newSize = size + (size > 1 ? size : 1);
    int32_t *newBegin = static_cast<int32_t *>(EconomyNew(static_cast<uint32_t>(newSize) * 8u));
    int32_t *newEnd = newBegin;
    for (int32_t *source = pairs->begin; source != pairs->end; source += 1)
        *newEnd++ = *source;
    newEnd[0] = key2C;
    newEnd[1] = key30;
    newEnd += 2;
    EconomyDelete(pairs->begin);
    pairs->begin = newBegin;
    pairs->end = newEnd;
    pairs->capacityEnd = newBegin + newSize * 2;
}

/* 0x1980CCB0 (thiscall, five arguments; ret 0x14; returns the count): see the header. */
int32_t EcoSectorStorage::CollectRecordPairsWithinLimit(int32_t key, int32_t x, int32_t y, int32_t limit, EcoPackedCellVector *pairs)
{
    int32_t count = 0;
    pairs->end = pairs->begin;
    int32_t buffer[40] = {};
    if (reinterpret_cast<CellPairCollectFn>(0x1980DAD0u)(this, key, buffer) == 0 || buffer[0] == 0)
        return 0;
    for (const int32_t *pair = buffer; pair[0] != 0; pair += 2) {
        EcoSectorRecord *record = FindKind2ByKeys2CAnd30(pair[0], pair[1]);
        if (record == nullptr)
            continue;
        const uint32_t packed = record->packedPoint44;
        const int32_t recordX = static_cast<int32_t>(packed & 0xFFFFu);
        const int32_t recordY = static_cast<int32_t>(packed) >> 16;
        if (PackedPointDistance(recordX - x, recordY - y) > limit)
            continue;
        AppendRecordPair(pairs, record->key2C, record->key30);
        ++count;
    }
    return count;
}

/* 0x1980B6C0 (thiscall, no arguments; ret 0; bool): see the header. */
bool EcoSectorStorage::ScanRecordsFromCursor()
{
    ++counter;
    reinterpret_cast<VoidThisNoArgumentFn>(0x198144B0u)(reinterpret_cast<void *>(0x1981A360u));
    if (reinterpret_cast<ByteThisNoArgumentFn>(0x1980FD10u)(this) == 1)
        return true;

    void *temporary = EconomyNew(0x18);
    if (temporary != nullptr)
        temporary = reinterpret_cast<ObjectConstructFn>(0x198142D0u)(temporary);

    if (recordCursor + 1 > records->count)
        recordCursor = 0;

    bool result = false;
    int32_t iteration = 0;
    for (;;) {
        EcoSectorRecord *record = nullptr;
        if (scanStartRecordId == 0) {
            record = reinterpret_cast<EcoSectorRecord *>(reinterpret_cast<ListFindByIndexFn>(0x19802CC0u)(records, recordCursor));
        } else {
            record = FindRecordById(static_cast<int32_t>(scanStartRecordId));
            if (record != nullptr)
                recordCursor = record->listNode.index;
        }
        if (record == nullptr) {
            result = true;
            break;
        }

        int32_t &continueScanFlag = *reinterpret_cast<int32_t *>(record->continueScanFlag);
        continueScanFlag = 0;
        if (record->subKind == 1) {
            if (reinterpret_cast<ByteThisNoArgumentFn>(VFUNC(record, 4))(record) != 0 &&
                reinterpret_cast<ByteThisNoArgumentFn>(VFUNC(record, 5))(record) != 0)
                record->subKind = 2;
        }
        if (record->subKind == 2) {
            if (reinterpret_cast<ByteThisNoArgumentFn>(VFUNC(record, 2))(record) == 1)
                reinterpret_cast<VoidThisNoArgumentFn>(VFUNC(record, 3))(record);
        }

        if (record->subKind == EcoSectorRecord::kExcludedSubKind) {
            reinterpret_cast<ListRemoveRecordFn>(0x19802E30u)(records, record);
            --recordCursor;
            result = false;
            break;
        }

        ++recordCursor;
        result = true;
        if (continueScanFlag != 1)
            break;
        result = false;
        ++iteration;
        if (iteration > 20) {
            result = true;
            break;
        }
    }

    EconomyDelete(temporary);
    return result;
}

/* 0x1980C590 (thiscall, four arguments; ret 0x10; returns the count): see the header. The listing's copy of the low byte of
 * the key is dead (it is stored to a local that is never read); the key is compared as a full dword. The count is the local
 * at the frame base, incremented after each recursion. */
int32_t EcoSectorStorage::CollectRecordsWithinLimit(uint32_t key, uint32_t packedPoint, int32_t limit, EcoPackedCellVector *cells)
{
    int32_t count = 0;
    const int32_t pointX = static_cast<int32_t>(packedPoint & 0xFFFFu);
    const int32_t pointY = static_cast<int32_t>(packedPoint) >> 16;
    EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->head);
    while (record != nullptr) {
        const bool eligible = record->subKind != EcoSectorRecord::kExcludedSubKind && record->kind == kKindTwo &&
                              static_cast<uint32_t>(record->key54) == key && record->isCollected == 0;
        if (eligible && NearestDistanceToPackedPoint(*record, pointX, pointY) < limit) {
            reinterpret_cast<VectorInsertFillFn>(0x198106A0u)(cells, cells->end, 1, reinterpret_cast<const int32_t *>(&record->key2C));
            record->isCollected = 1;
            CollectRecordsWithinLimit(key, record->packedPoint44, limit, cells);
            ++count;
        }
        record = reinterpret_cast<EcoSectorRecord *>(record->listNode.next);
    }
    EconomyDelete(nullptr);
    return count;
}

/* 0x1980C2E0 (thiscall, five arguments, the last three unused; ret 0x14; bool in al). See the header. */
bool EcoSectorStorage::FindBestCellInWindow(int32_t firstArgument, int32_t secondArgument, int32_t unusedThird,
                                            int32_t unusedFourth, int32_t unusedFifth)
{
    (void)unusedThird;
    (void)unusedFourth;
    (void)unusedFifth;
    void *evaluator = parent->evaluatorObject;

    const int32_t step0 = reinterpret_cast<EvaluatorSlotThirtyOneFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 31)))(
        evaluator, secondArgument);
    uint32_t secondOutUnsigned13 = 0;
    uint32_t firstOutUnsigned13 = 0;
    reinterpret_cast<EvaluatorSlotFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 13)))(evaluator, firstArgument, &secondOutUnsigned13,
                                                                                        &firstOutUnsigned13);
    const int32_t centreSecond = static_cast<int32_t>(secondOutUnsigned13);
    const int32_t centreFirst = static_cast<int32_t>(firstOutUnsigned13);
    const int32_t r = reinterpret_cast<ClassifyFn>(0x19809C00u)(
        reinterpret_cast<void *>(static_cast<uintptr_t>(parentSecondDword)), secondArgument, kind);

    int32_t localOut30 = 0;
    int32_t firstOut30 = 0;
    reinterpret_cast<EvaluatorSlotThirtyFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 30)))(evaluator, firstArgument, &localOut30,
                                                                                            &firstOut30);
    int32_t best = reinterpret_cast<EvaluatorSlotIntFourFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 27)))(
        evaluator, secondArgument, localOut30, firstOut30);

    bool keptAny = false;
    int32_t cellX = 0;
    int32_t cellY = 0;
    if (best != 0) {
        cellX = localOut30;
        cellY = firstOut30;
        if (secondArgument == 11 && best > 50)
            return false;
        if (secondArgument == 35 && best > 7)
            return false;
        if (secondArgument == 36 && best > 110)
            return false;
    }

    const int32_t step = step0 / 2;
    int32_t score = 0;
    for (int32_t x = centreSecond - 16; x <= centreSecond + 16; x += step) {
        for (int32_t y = centreFirst - 16; y <= centreFirst + 16; y += step) {
            if (r == -6 || r == -3 || r == -2)
                score = reinterpret_cast<EvaluatorSlotIntFourFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 27)))(
                    evaluator, secondArgument, x, y);
            if (score > best) {
                best = score;
                cellX = x;
                cellY = y;
                keptAny = true;
            }
        }
    }

    if (keptAny)
        reinterpret_cast<EvaluatorSlotVoidThreeFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 29)))(evaluator, firstArgument, cellX,
                                                                                                    cellY);
    return keptAny;
}

/* 0x1980B5E0 (thiscall, three arguments; ret 0xC; returns this). See the header for the exception frame, which is not
 * reproduced. */
EcoSectorStorage *EcoSectorStorage::Initialize(EcoSectorParent *parentObject, int32_t secondArgumentValue, int32_t kindValue)
{
    secondArgument = static_cast<uint32_t>(secondArgumentValue);
    kind = kindValue;
    nextRecordId = 1;
    scanStartRecordId = 0;
    parent = parentObject;
    keyAtZero = parentObject->key0C;
    parentSecondDword = parentObject->key14;
    void *economyObjectMemory = EconomyNew(0x328u);
    economyObject = economyObjectMemory != nullptr
                        ? reinterpret_cast<EconomyObjectInitFn>(0x19807AE0u)(economyObjectMemory, this)
                        : nullptr;
    reinterpret_cast<StorageSetupFn>(0x1980AAD0u)(this);
    BuildKindSlots();
    return this;
}

/* 0x1980B0A0 (thiscall, ret 0): the calls of the listing in order. Each BuildEconomySlot call is one 0x19807B10 call with
 * the listing's pushes as its arguments (arg1 is the last push); the kind is read from +0x18 at each push. */
void EcoSectorStorage::BuildKindSlots()
{
    if (kind == 1) { /* 0x1980B0A9 */
        BuildEconomySlot(1, 0x20, 0, 0, 0x28, 0, 0, 0x2710, 0);
        BuildEconomySlot(kind, 7, 0, 0, 0xa0, 0, 0, 0x2710, 0);
        BuildEconomySlot(kind, 0x17, 0, 0, 0x19, 0x4e20, 4, 0x2710, 0);
    }
    if (kind == 2) { /* 0x1980B110 */
        BuildEconomySlot(2, 0x20, 0, 0, 0x50, 0, 0, 0x2710, 0);
        BuildEconomySlot(kind, 7, 0, 0, 0x66, 0, 0, 0x2710, 0);
        BuildEconomySlot(kind, 0x23, 0, 0, 0x19, 0x4e20, 4, 0x2710, 0);
    }
    if (kind == 4) { /* 0x1980B174 */
        BuildEconomySlot(4, 0x20, 0, 0, 0x50, 0, 0, 0x2710, 0);
        BuildEconomySlot(kind, 7, 0, 0, 0x66, 0, 0, 0x2710, 0);
        BuildEconomySlot(kind, 0x29, 0, 0, 0x19, 0x4e20, 4, 0x2710, 0);
    }
    if (kind == 0) { /* 0x1980B1D9 */
        BuildEconomySlot(0, 0x20, 0, 0, 0x3c, 0, 0, 0x2710, 0);
        BuildEconomySlot(kind, 7, 0, 0, 0x9b, 0, 0, 0x2710, 0);
        BuildEconomySlot(kind, 0x25, 0, 0, 0x19, 0x4e20, 4, 0x2710, 0);
    }
    BuildEconomySlot(kind, 0x22, 0, 0, 0x19, 0xfa0, 2, 0x2710, 0);
    BuildEconomySlot(kind, 0xe, 0, 0, 0x19, 0x1388, 3, 0x2710, 0);
    BuildEconomySlot(kind, 9, 0, 0, 0x14, 0x1388, 5, 0x2710, 0);
    BuildEconomySlot(kind, 0x18, 0, 0, 0x14, 0x1388, 6, 0x2710, 0);
    BuildEconomySlot(kind, 0xb, 0, 0, 0x32, 0x1388, 2, 0x2710, 0);
    BuildEconomySlot(kind, 0x22, 0, 1, 0x32, 0x2710, 3, 0x2710, 0);
    BuildEconomySlot(kind, 0x22, 0, 2, 0x64, 0x2ee0, 9, 0x2710, 0);
    BuildEconomySlot(kind, 9, 0, 1, 0x28, 0x2ee0, 0xa, 0x2710, 0);
    BuildEconomySlot(kind, 0x18, 0, 1, 0x28, 0x2ee0, 0xa, 0x2710, 0);
}

/* 0x1980B680 (thiscall, ret 0):
 *   edi = records; if (edi) { 0x19802C20(edi); EconomyDelete(edi); }
 *   esi = economyObject; if (esi) { 0x19807B00(esi); EconomyDelete(esi); }
 * The fields are not cleared afterwards. */
void EcoSectorStorage::ReleaseOwnedObjects()
{
    if (records != nullptr) {
        reinterpret_cast<NodeListClearFn>(0x19802C20u)(records);
        EconomyDelete(records);
    }
    if (economyObject != nullptr) {
        reinterpret_cast<EconomyObjectDestroyFn>(0x19807B00u)(economyObject);
        EconomyDelete(economyObject);
    }
}

/* 0x1980C510 (thiscall, ret 0; bool in al):
 *   The loop walks the records from the head. A record of kind 2 is passed on when its key30 is not 1: the evaluator's
 *   slot 13 gets (the record's key2C, then the out values). A record of kind 9 is passed on when its key34 is not 1: slot
 *   13 gets (key30). The subKind 3 records are skipped first. The evaluator is read from parent->evaluatorObject before each
 *   call (the original loads [parent + 0x18] each time). The result is always true (bl = 1 in the listing). */
bool EcoSectorStorage::EvaluateRecords()
{
    uint32_t outputs[2] = {0, 0};
    EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->head);
    while (record != nullptr) {
        if (record->subKind != EcoSectorRecord::kExcludedSubKind) {
            if (record->kind == kKindTwo && record->key30 != 1) {
                void *evaluator = parent->evaluatorObject;
                reinterpret_cast<EvaluatorSlotFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 13)))(
                    evaluator, record->key2C, &outputs[1], &outputs[0]);
            }
            if (record->kind == kKindNine && record->key34 != 1) {
                void *evaluator = parent->evaluatorObject;
                reinterpret_cast<EvaluatorSlotFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 13)))(
                    evaluator, record->key30, &outputs[1], &outputs[0]);
            }
        }
        record = reinterpret_cast<EcoSectorRecord *>(record->listNode.next);
    }
    return true;
}

/* ---- thunks: original calling convention and ret N ---- */

int32_t CC_THISCALL S4R_EcoSectorStorage_NextRecordId(EcoSectorStorage *self)
{
    const int32_t result = self->NextRecordId();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoSectorStorage_AddRecord(EcoSectorStorage *self, EcoSectorRecord *record)
{
    const int32_t result = self->AddRecord(record);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoSectorStorage_AddRecordWithValue(EcoSectorStorage *self, EcoSectorRecord *record, int32_t value)
{
    const int32_t result = self->AddRecordWithValue(record, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoSectorRecord *CC_THISCALL S4R_EcoSectorStorage_FindRecordById(EcoSectorStorage *self, int32_t id)
{
    EcoSectorRecord *result = self->FindRecordById(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoSectorRecord *CC_THISCALL S4R_EcoSectorStorage_FindRecordByKind(EcoSectorStorage *self, int32_t kind)
{
    EcoSectorRecord *result = self->FindRecordByKind(kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoSectorRecord *CC_THISCALL S4R_EcoSectorStorage_FindKind4ByKey34(EcoSectorStorage *self, int32_t key34)
{
    EcoSectorRecord *result = self->FindKind4ByKey34(key34);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoSectorRecord *CC_THISCALL S4R_EcoSectorStorage_FindKind5ByKey2C(EcoSectorStorage *self, int32_t key2C)
{
    EcoSectorRecord *result = self->FindKind5ByKey2C(key2C);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoSectorRecord *CC_THISCALL S4R_EcoSectorStorage_FindKind2ByKeys2CAnd30(EcoSectorStorage *self, int32_t key2C, int32_t key30)
{
    EcoSectorRecord *result = self->FindKind2ByKeys2CAnd30(key2C, key30);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoSectorRecord *CC_THISCALL S4R_EcoSectorStorage_FindKind7ByKey58(EcoSectorStorage *self, int32_t key58)
{
    EcoSectorRecord *result = self->FindKind7ByKey58(key58);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_EcoSectorStorage_ForwardToKind6Record(EcoSectorStorage *self, int32_t first, int32_t second)
{
    const uint32_t result = self->ForwardToKind6Record(first, second);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoSectorRecord *CC_THISCALL S4R_EcoSectorStorage_FindKind9ByKeys30And34(EcoSectorStorage *self, int32_t key30, int32_t key34)
{
    EcoSectorRecord *result = self->FindKind9ByKeys30And34(key30, key34);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoSectorStorage_CopyKind9Entries(EcoSectorStorage *self, EcoSectorStorage::OutputEntry *entries)
{
    const bool result = self->CopyKind9Entries(entries);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoSectorRecord *CC_THISCALL S4R_EcoSectorStorage_FindKind9ByPackedPoint(EcoSectorStorage *self, int32_t x, int32_t y)
{
    EcoSectorRecord *result = self->FindKind9ByPackedPoint(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoSectorRecord *CC_THISCALL S4R_EcoSectorStorage_FindKind2ClearedByKey54(EcoSectorStorage *self, int32_t key54)
{
    EcoSectorRecord *result = self->FindKind2ClearedByKey54(key54);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoSectorStorage_ClearKind2Flags(EcoSectorStorage *self)
{
    self->ClearKind2Flags();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_EcoSectorStorage_ReleaseOwnedObjects(EcoSectorStorage *self)
{
    self->ReleaseOwnedObjects();
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_EcoSectorStorage_EvaluateRecords(EcoSectorStorage *self)
{
    const bool result = self->EvaluateRecords();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoSectorStorage_CountForCode(EcoSectorStorage *self, int32_t code)
{
    const int32_t result = self->CountForCode(code);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoSectorStorage_CountForCodeWithinLimit(EcoSectorStorage *self, int32_t code)
{
    const bool result = self->CountForCodeWithinLimit(code);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoSectorStorage_UpdateNearestDistance(EcoSectorStorage *self, int32_t key, int32_t x, int32_t y,
                                                            int32_t *best)
{
    const bool result = self->UpdateNearestDistance(key, x, y, best);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoSectorStorage_NearRecordWithinLimit(EcoSectorStorage *self, int32_t unusedFirst, int32_t key, int32_t x,
                                                            int32_t y, int32_t limit)
{
    const bool result = self->NearRecordWithinLimit(unusedFirst, key, x, y, limit);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoSectorStorage_BuildKindSlots(EcoSectorStorage *self)
{
    self->BuildKindSlots();
    S4R_NO_TAIL_JUMP();
}

EcoSectorStorage *CC_THISCALL S4R_EcoSectorStorage_Initialize(EcoSectorStorage *self, EcoSectorParent *parentObject,
                                                             int32_t secondArgumentValue, int32_t kindValue)
{
    EcoSectorStorage *result = self->Initialize(parentObject, secondArgumentValue, kindValue);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoSectorStorage_CollectCellsAroundKind2(EcoSectorStorage *self, int32_t key, EcoPackedCellVector *cells)
{
    const int32_t result = self->CollectCellsAroundKind2(key, cells);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoSectorStorage_ClassifyAtCell(EcoSectorStorage *self, int32_t firstArgument, int32_t secondArgument)
{
    const int32_t result = self->ClassifyAtCell(firstArgument, secondArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoSectorStorage_CountMatchingCells(EcoSectorStorage *self, int32_t firstArgument, int32_t secondArgument,
                                                            int32_t thirdArgument)
{
    const int32_t result = self->CountMatchingCells(firstArgument, secondArgument, thirdArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoSectorStorage_UpdateBestCell(EcoSectorStorage *self, int32_t firstArgument, int32_t secondArgument,
                                                     int32_t unusedThird, int32_t unusedFourth)
{
    const bool result = self->UpdateBestCell(firstArgument, secondArgument, unusedThird, unusedFourth);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoSectorStorage_ScanRecordsFromCursor(EcoSectorStorage *self)
{
    const bool result = self->ScanRecordsFromCursor();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoSectorStorage_CollectRecordPairsWithinLimit(EcoSectorStorage *self, int32_t key, int32_t x, int32_t y,
                                                                     int32_t limit, EcoPackedCellVector *pairs)
{
    const int32_t result = self->CollectRecordPairsWithinLimit(key, x, y, limit, pairs);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoSectorStorage_CollectRecordsWithinLimit(EcoSectorStorage *self, uint32_t key, uint32_t packedPoint,
                                                                   int32_t limit, EcoPackedCellVector *cells)
{
    const int32_t result = self->CollectRecordsWithinLimit(key, packedPoint, limit, cells);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoSectorStorage_FindBestCellInWindow(EcoSectorStorage *self, int32_t firstArgument, int32_t secondArgument,
                                                           int32_t unusedThird, int32_t unusedFourth, int32_t unusedFifth)
{
    const bool result = self->FindBestCellInWindow(firstArgument, secondArgument, unusedThird, unusedFourth, unusedFifth);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
