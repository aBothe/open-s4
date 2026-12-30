/*
 * EcoLinkedRecord.hpp - a scored list node of EconomyAI.dll (vtable 0x198162DC of the original): a candidate of the planner,
 * ordered by the double at +0x20. The class name is a guess. The fields of the constructor (+0x0C to +0x34) are mapped; the rest
 * of the object is not.
 */
#ifndef S4R_ECONOMYAI_ECOLINKEDRECORD_HPP
#define S4R_ECONOMYAI_ECOLINKEDRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoLinkedRecordSource.hpp"
#include "engine/economyai/records/EcoScoredNode.hpp"

namespace engine::economyai {

class EcoLinkedRecord final : public EcoScoredNode {
public:
    /* 0x19814050 (thiscall, five arguments; ret 0x14; returns this): copies the words of the source (+0x00, +0x04, +0x08) and
     * the table entry the third argument selects. The fourth argument goes to +0x34, and to +0x2C when the copy of +0x08 is
     * 0x2E. The fifth argument is stored as a double. */
    EcoLinkedRecord(int32_t firstArgument, const EcoLinkedRecordSource *source, int32_t tableIndex, int32_t fourthArgument,
                    int32_t fifthArgument);

    /* 0x198140C0 (slot 2, returns st0): the double at +0x20 */
    double Score() const override;

    int32_t firstArgument;   /* +0x0C: first argument of the constructor */
    int32_t copiedWordAt08;  /* +0x10: copy of source->wordAt08 */
    int32_t copiedWordAt00;  /* +0x14: copy of source->wordAt00 */
    int32_t copiedWordAt04;  /* +0x18: copy of source->wordAt04 */
    uint8_t unmappedBeforeDouble[0x04]; /* +0x1C: not known */
    double doubleValue;      /* +0x20: the fifth argument as a double */
    int32_t tableWord;       /* +0x28: word of the selected table entry */
    int32_t conditionalWord; /* +0x2C: the fourth argument when copiedWordAt08 is 0x2E */
    uint8_t tableFlag;       /* +0x30: flag byte of the selected table entry */
    uint8_t unmappedAfterFlag[3]; /* +0x31: not known */
    int32_t fourthArgument;  /* +0x34: fourth argument of the constructor */
};

static_assert(offsetof(EcoLinkedRecord, firstArgument) == 0x0C, "EcoLinkedRecord::firstArgument");
static_assert(offsetof(EcoLinkedRecord, copiedWordAt08) == 0x10, "EcoLinkedRecord::copiedWordAt08");
static_assert(offsetof(EcoLinkedRecord, copiedWordAt00) == 0x14, "EcoLinkedRecord::copiedWordAt00");
static_assert(offsetof(EcoLinkedRecord, copiedWordAt04) == 0x18, "EcoLinkedRecord::copiedWordAt04");
static_assert(offsetof(EcoLinkedRecord, doubleValue) == 0x20, "EcoLinkedRecord::doubleValue");
static_assert(offsetof(EcoLinkedRecord, tableWord) == 0x28, "EcoLinkedRecord::tableWord");
static_assert(offsetof(EcoLinkedRecord, conditionalWord) == 0x2C, "EcoLinkedRecord::conditionalWord");
static_assert(offsetof(EcoLinkedRecord, tableFlag) == 0x30, "EcoLinkedRecord::tableFlag");
static_assert(offsetof(EcoLinkedRecord, fourthArgument) == 0x34, "EcoLinkedRecord::fourthArgument");
static_assert(sizeof(EcoLinkedRecord) == 0x38, "EcoLinkedRecord size");

} /* namespace engine::economyai */

#endif
