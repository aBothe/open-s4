/*
 * EcoLinkedRecordTableEntry.hpp - one 8-byte entry of the table that EcoLinkedRecordSource points to at +0x40 (the table is
 * read by EcoLinkedRecord::ConstructFromSource, 0x19814050). The name is a guess from that use.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOLINKEDRECORDTABLEENTRY_HPP
#define S4R_ENGINE_ECONOMYAI_ECOLINKEDRECORDTABLEENTRY_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine::economyai {

struct EcoLinkedRecordTableEntry {
    uint32_t word;       /* +0x00: copied into the record at +0x28 */
    uint8_t flag;        /* +0x04: copied into the record at +0x30 */
    uint8_t unmapped[3]; /* +0x05: not read */
};

static_assert(offsetof(EcoLinkedRecordTableEntry, word) == 0x00, "EcoLinkedRecordTableEntry::word");
static_assert(offsetof(EcoLinkedRecordTableEntry, flag) == 0x04, "EcoLinkedRecordTableEntry::flag");
static_assert(sizeof(EcoLinkedRecordTableEntry) == 0x08, "EcoLinkedRecordTableEntry size");

} /* namespace engine::economyai */

#endif
