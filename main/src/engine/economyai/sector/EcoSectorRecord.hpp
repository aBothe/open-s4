/*
 * EcoSectorRecord.hpp - the abstract base of the production records of an eco sector of EconomyAI.dll: the nodes of the
 * record list of an EcoSectorStorage. The class name is a guess from the list scans. The DLL's table of this class is
 * 0x19816128 (slot 0 0x198051B0, slot 1 0x19802CB0, slots 2..5 pure). The scan of the storage
 * (EcoSectorStorage::ScanRecordsFromCursor) calls the four virtual methods.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSECTORRECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSECTORRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"

namespace engine::economyai {

class EcoSectorStorage;

class EcoSectorRecord : public EcoListNode {
public:
    /* sub kind value the scans skip */
    static constexpr int32_t kExcludedSubKind = 3;

    /* slot 2: called first by the scan */
    virtual bool Review() = 0;
    /* slot 3: the action; the scan does not read the result */
    virtual bool Execute() = 0;
    /* slot 4 */
    virtual bool IsReadyToStart() = 0;
    /* slot 5 */
    virtual bool TryStart() = 0;

    /* No member has an initialiser: each constructor writes exactly the fields the original writes. */

    /* +0x0C: the record's id, taken from the owner's counter (EcoSectorStorage::NextRecordId) when it is added */
    int32_t id;
    /* +0x10: the record kind the scans compare; it identifies the derived class */
    int32_t kind;
    /* +0x14: the sub kind; the scans skip records whose sub kind is kExcludedSubKind */
    int32_t subKind;
    /* +0x18 .. +0x1F: not known */
    uint8_t unknown18[0x08];
    /* +0x20: a value stored by EcoSectorStorage::AddRecordWithValue; several classes keep a record id here */
    int32_t storedValue;
    /* +0x24: a dword the scan loop of EcoSectorStorage clears before each record's methods and reads after them: the loop goes
     * on only while it is 1. The name is a guess from that use. */
    int32_t continueScanFlag;
    /* +0x28: the owner the record was added to (EcoSectorStorage::AddRecord) */
    EcoSectorStorage *owner;
};

static_assert(offsetof(EcoSectorRecord, id) == 0x0C, "EcoSectorRecord::id");
static_assert(offsetof(EcoSectorRecord, kind) == 0x10, "EcoSectorRecord::kind");
static_assert(offsetof(EcoSectorRecord, subKind) == 0x14, "EcoSectorRecord::subKind");
static_assert(offsetof(EcoSectorRecord, storedValue) == 0x20, "EcoSectorRecord::storedValue");
static_assert(offsetof(EcoSectorRecord, continueScanFlag) == 0x24, "EcoSectorRecord::continueScanFlag");
static_assert(offsetof(EcoSectorRecord, owner) == 0x28, "EcoSectorRecord::owner");
static_assert(sizeof(EcoSectorRecord) == 0x2C, "EcoSectorRecord size");

} /* namespace engine::economyai */

#endif
