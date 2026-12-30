/*
 * EcoSectorRecord.hpp - a production record of an eco sector of EconomyAI.dll, a node of the EcoNodeList of its owner
 * EcoSectorStorage. The class name is a guess from the list scans (0x19802C30 appends it, the owner's functions search it by
 * kind and by keys); the owner and the kind values are not known beyond what the scans compare. Only the fields the ported
 * functions touch are declared; the rest of the record (size not known) stays as bytes.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSECTORRECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSECTORRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/sector/IEcoSectorRecordSlots.hpp"

namespace engine::economyai {

class EcoSectorStorage;

class EcoSectorRecord {
public:
    /* the base part of the list node: vptr (+0x00), next (+0x04), index (+0x08) */
    EcoListNode listNode;

    /* +0x0C: the record's id, taken from the owner's counter (EcoSectorStorage::NextRecordId) when it is added */
    int32_t id;
    /* +0x10: the record kind the scans compare (2, 4, 5, 6, 7, 9 in the ported code) */
    int32_t kind;
    /* +0x14: the sub kind; the scans skip records whose sub kind is kExcludedSubKind */
    int32_t subKind;
    /* +0x18 .. +0x1F: not known */
    uint8_t unknown18[0x08];
    /* +0x20: a value stored by EcoSectorStorage::AddRecordWithValue (meaning not known) */
    int32_t storedValue;
    /* +0x24 .. +0x27: a dword the scan loop of EcoSectorStorage clears before each record's handlers and reads after them: the
     * loop goes on only while it is 1. The name is a guess from that use; the writer is not identified. */
    int32_t continueScanFlag;
    /* +0x28: the owner the record was added to (EcoSectorStorage::AddRecord) */
    EcoSectorStorage *owner;
    /* +0x2C, +0x30, +0x34: keys the scans compare (meanings not known) */
    int32_t key2C;
    int32_t key30;
    int32_t key34;
    /* +0x38 and +0x3C: a value of kind 9 records (+0x38, compared with 1 and with 0 by the kind 9 scans) and of kind 6 records
     * (the array of packed points, begin and end pointers, read by EcoSectorStorage::NearestKind6Point). Same bytes, two uses. */
    union {
        int32_t value38;
        uint32_t *pointsBegin;
    };
    /* +0x3C, +0x40: values copied by EcoSectorStorage::CopyKind9Entries (meanings not known); +0x3C is the end pointer of the
     * kind 6 point array */
    union {
        int32_t key3C;
        uint32_t *pointsEnd;
    };
    int32_t key40;
    /* +0x44: a point, the low 16 bits x and the high 16 bits y (guess from EcoSectorStorage::FindKind9ByPackedPoint) */
    uint32_t packedPoint44;
    /* +0x48 .. +0x4B: not known */
    uint8_t unknown48[0x04];
    /* +0x4C: set to 1 on the kind 6 record by EcoSectorStorage::UpdateKindSevenNodes (meaning not known) */
    uint8_t updatedFlag4C;
    /* +0x4D .. +0x53: not known */
    uint8_t unknown4D[0x07];
    /* +0x54: key the kind 2 scan compares (meaning not known) */
    int32_t key54;
    /* +0x58: key the kind 7 scan compares (meaning not known) */
    int32_t key58;
    /* +0x5C: read by EcoSectorAgent::ChooseAction for the goal record (kind 3) as a count (meaning not known) */
    int32_t key5C;
    /* +0x60 .. +0x63: not known */
    uint8_t unknown60[0x04];
    /* +0x64: set when a flood fill (EcoSectorStorage::CollectRecordsWithinLimit) has collected this record's key2C; cleared by
     * EcoSectorStorage::ClearKind2Flags; the key54 search skips collected records. The name is a guess from those uses. */
    uint8_t isCollected;
    /* +0x65: set by EcoGoalSlots::Update once the record has been counted as wanting its key (kind 2 records) */
    uint8_t isCounted;

    /* the slots of the record's own table (the vptr is the first dword, listNode) */
    IEcoSectorRecordSlots &Slots() { return *reinterpret_cast<IEcoSectorRecordSlots *>(this); }

    /* sub kind value the scans skip */
    static constexpr int32_t kExcludedSubKind = 3;

    /* 0x198043E0 (thiscall, no arguments; ret 0; returns al): when key34 is 1 the record is accepted as it is. Otherwise the
     * evaluator (owner->parent->evaluatorObject) answers its slot 76 for key30; a rejected record gets subKind kExcludedSubKind. */
    bool ApplyEvaluatorAcceptance();
    /* 0x19804410 (thiscall, no arguments; ret 0; returns al): the evaluator's slot 9 for the packed point44 (x in the low 16 bits,
     * y in the high 16 bits, signed) with key2C. */
    bool IsPackedPointAccepted();
    /* 0x198046E0 (thiscall, one argument: the other record; ret 4; returns al): clears key2C, then walks the owner's records. A
     * kind 7 record with another id, or a kind 9 record whose key2C is 0x2E or 0x2F, makes the answer false. */
    bool IsNotBlockedBy(EcoSectorRecord *other);
    /* 0x19804F50 (thiscall, no arguments; ret 0; returns 1 in eax): adds an EcoDemandRecord child (kind 0x0B, key58 as its third value)
     * to the owner with this record's id as the value; key54 takes the child's id and subKind becomes 1. */
    int32_t AddDemandChild();
    /* 0x198055D0 (thiscall, no arguments; ret 0; returns eax): the code limits of codes 0x11, 4 and 1 (0x1980DB90 on the owner)
     * sum to x (plus 2); the evaluator's slot 36 gives r1 for (0x22) and r2 for (8); the result is r2 + r1 + 10 * x. */
    int32_t EvaluateLimitTotal();
    /* 0x19805930 (thiscall, no arguments; ret 0; returns eax): sums the kind 2 counts for keys 0x11, 4 and 1 (0x1980DC50 on the owner),
     * asks the evaluator's slot 38 for (1), clamps the value to 5..80 and passes it to the evaluator's slot 78 (after slot 80 with 0xC).
     * The result is the one of slot 78 (the listing returns eax as it is). */
    int32_t PushCountedLimitToEvaluator();
    /* 0x19807710 (thiscall, two arguments: firstValue, secondValue; ret 8; returns al): the list at key54 (read as an
     * EcoAllocatedRecord; the field is an int in the other kinds, so the kind 5 use is a guess) is walked by index up to its count
     * (+0x08 of that record). True for the first node with firstValue - node.firstValue < 1 and secondValue - node.secondValue < 1
     * (signed differences of the node fields at +0x0C and +0x10). The name is a guess. */
    bool IsCoveredByNodeList(int32_t firstValue, int32_t secondValue);
    /* 0x19805590 (stdcall, one argument; ret 4; returns eax): ((value - 20) / 6 + 5), kept within 5..15. */
    static int32_t ClampedCountFromValue(int32_t value);
};

static_assert(offsetof(EcoSectorRecord, listNode) == 0x00, "EcoSectorRecord::listNode");
static_assert(offsetof(EcoSectorRecord, id) == 0x0C, "EcoSectorRecord::id");
static_assert(offsetof(EcoSectorRecord, kind) == 0x10, "EcoSectorRecord::kind");
static_assert(offsetof(EcoSectorRecord, subKind) == 0x14, "EcoSectorRecord::subKind");
static_assert(offsetof(EcoSectorRecord, storedValue) == 0x20, "EcoSectorRecord::storedValue");
static_assert(offsetof(EcoSectorRecord, continueScanFlag) == 0x24, "EcoSectorRecord::continueScanFlag");
static_assert(offsetof(EcoSectorRecord, owner) == 0x28, "EcoSectorRecord::owner");
static_assert(offsetof(EcoSectorRecord, key2C) == 0x2C, "EcoSectorRecord::key2C");
static_assert(offsetof(EcoSectorRecord, key30) == 0x30, "EcoSectorRecord::key30");
static_assert(offsetof(EcoSectorRecord, key34) == 0x34, "EcoSectorRecord::key34");
static_assert(offsetof(EcoSectorRecord, key3C) == 0x3C, "EcoSectorRecord::key3C");
static_assert(offsetof(EcoSectorRecord, key40) == 0x40, "EcoSectorRecord::key40");
static_assert(offsetof(EcoSectorRecord, packedPoint44) == 0x44, "EcoSectorRecord::packedPoint44");
static_assert(offsetof(EcoSectorRecord, key54) == 0x54, "EcoSectorRecord::key54");
static_assert(offsetof(EcoSectorRecord, key58) == 0x58, "EcoSectorRecord::key58");
static_assert(offsetof(EcoSectorRecord, isCollected) == 0x64, "EcoSectorRecord::isCollected");
static_assert(offsetof(EcoSectorRecord, isCounted) == 0x65, "EcoSectorRecord::isCounted");

/* hook thunks of EcoSectorRecord (original calling convention, ret N as the listing) */
bool CC_THISCALL S4R_EcoSectorRecord_ApplyEvaluatorAcceptance(EcoSectorRecord *self);
bool CC_THISCALL S4R_EcoSectorRecord_IsPackedPointAccepted(EcoSectorRecord *self);
bool CC_THISCALL S4R_EcoSectorRecord_IsNotBlockedBy(EcoSectorRecord *self, EcoSectorRecord *other);
int32_t CC_THISCALL S4R_EcoSectorRecord_AddDemandChild(EcoSectorRecord *self);
int32_t CC_THISCALL S4R_EcoSectorRecord_EvaluateLimitTotal(EcoSectorRecord *self);
int32_t CC_THISCALL S4R_EcoSectorRecord_PushCountedLimitToEvaluator(EcoSectorRecord *self);
bool CC_THISCALL S4R_EcoSectorRecord_IsCoveredByNodeList(EcoSectorRecord *self, int32_t firstValue, int32_t secondValue);
int32_t CC_STDCALL S4R_EcoSectorRecord_ClampedCountFromValue(int32_t value);

} /* namespace engine::economyai */

#endif
