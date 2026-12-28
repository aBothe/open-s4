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
#include "engine/economyai/EcoListNode.hpp"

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
    uint8_t continueScanFlag[0x04];
    /* +0x28: the owner the record was added to (EcoSectorStorage::AddRecord) */
    EcoSectorStorage *owner;
    /* +0x2C, +0x30, +0x34: keys the scans compare (meanings not known) */
    int32_t key2C;
    int32_t key30;
    int32_t key34;
    /* +0x38: not known */
    uint8_t unknown38[0x04];
    /* +0x3C, +0x40: values copied by EcoSectorStorage::CopyKind9Entries (meanings not known) */
    int32_t key3C;
    int32_t key40;
    /* +0x44: a point, the low 16 bits x and the high 16 bits y (guess from EcoSectorStorage::FindKind9ByPackedPoint) */
    uint32_t packedPoint44;
    /* +0x48 .. +0x53: not known */
    uint8_t unknown48[0x0C];
    /* +0x54: key the kind 2 scan compares (meaning not known) */
    int32_t key54;
    /* +0x58: key the kind 7 scan compares (meaning not known) */
    int32_t key58;
    /* +0x5C .. +0x63: not known */
    uint8_t unknown5C[0x08];
    /* +0x64: set when a flood fill (EcoSectorStorage::CollectRecordsWithinLimit) has collected this record's key2C; cleared by
     * EcoSectorStorage::ClearKind2Flags; the key54 search skips collected records. The name is a guess from those uses. */
    uint8_t isCollected;

    /* sub kind value the scans skip */
    static constexpr int32_t kExcludedSubKind = 3;
};

static_assert(offsetof(EcoSectorRecord, listNode) == 0x00, "EcoSectorRecord::listNode");
static_assert(offsetof(EcoSectorRecord, id) == 0x0C, "EcoSectorRecord::id");
static_assert(offsetof(EcoSectorRecord, kind) == 0x10, "EcoSectorRecord::kind");
static_assert(offsetof(EcoSectorRecord, subKind) == 0x14, "EcoSectorRecord::subKind");
static_assert(offsetof(EcoSectorRecord, storedValue) == 0x20, "EcoSectorRecord::storedValue");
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

} /* namespace engine::economyai */

#endif
