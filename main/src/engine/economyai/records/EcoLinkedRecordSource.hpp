/*
 * EcoLinkedRecordSource.hpp - the argument of EcoLinkedRecord::ConstructFromSource (0x19814050): three dwords at +0x00,
 * +0x04 and +0x08, and a pointer at +0x40 to a table of EcoLinkedRecordTableEntry. The name is a guess; the rest of the
 * object is not mapped.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOLINKEDRECORDSOURCE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOLINKEDRECORDSOURCE_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/economyai/records/EcoLinkedRecordTableEntry.hpp"

namespace engine::economyai {

struct EcoLinkedRecordSource {
    int32_t wordAt00;                                     /* +0x00 */
    int32_t wordAt04;                                     /* +0x04 */
    int32_t wordAt08;                                     /* +0x08: compared with 0x2E by the constructor */
    uint8_t unmappedBeforeTable[0x40 - 0x0C];             /* +0x0C: not read by the constructor */
    const EcoLinkedRecordTableEntry *table;               /* +0x40 */
};

static_assert(offsetof(EcoLinkedRecordSource, wordAt00) == 0x00, "EcoLinkedRecordSource::wordAt00");
static_assert(offsetof(EcoLinkedRecordSource, wordAt04) == 0x04, "EcoLinkedRecordSource::wordAt04");
static_assert(offsetof(EcoLinkedRecordSource, wordAt08) == 0x08, "EcoLinkedRecordSource::wordAt08");
static_assert(offsetof(EcoLinkedRecordSource, table) == 0x40, "EcoLinkedRecordSource::table");

} /* namespace engine::economyai */

#endif
