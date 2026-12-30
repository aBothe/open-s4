/*
 * EcoCandidateNodeEntry.hpp - one entry of the zero-terminated node list that 0x1980A1E0 of EconomyAI.dll fills and 0x1980A750
 * reads: 0x2C bytes, behind a header of 0x0C bytes (Buffer). The class name is a guess. The entry is free when its id is 0.
 * It is the same block that EcoSectorStorage::CopyKind9Entries fills (its OutputEntry), with the fields of a node.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOCANDIDATENODEENTRY_HPP
#define S4R_ENGINE_ECONOMYAI_ECOCANDIDATENODEENTRY_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine::economyai {

struct EcoCandidateNodeEntry {
    /* the caller's buffer: the header is not known */
    struct Buffer;

    int32_t id;                   /* +0x00: EcoNode::id */
    int32_t kind;                 /* +0x04: EcoNode::kind */
    int32_t stateFlag;            /* +0x08: EcoNode::stateFlag */
    int32_t field18;              /* +0x0C: EcoNode::field18 */
    uint8_t unknown10[0x04];      /* +0x10 */
    int32_t linkedId;             /* +0x14: EcoNode::linkedId */
    int32_t blockedPosition;      /* +0x18: a 16.16 position compared with the candidate point, 0 for none (guess) */
    uint8_t unknown1C[0x10];      /* +0x1C .. +0x2B */
};

struct EcoCandidateNodeEntry::Buffer {
    uint8_t header[0x0C];
    EcoCandidateNodeEntry entries[1];
};

static_assert(sizeof(EcoCandidateNodeEntry) == 0x2C, "EcoCandidateNodeEntry size");
static_assert(offsetof(EcoCandidateNodeEntry, linkedId) == 0x14, "EcoCandidateNodeEntry::linkedId");
static_assert(offsetof(EcoCandidateNodeEntry, blockedPosition) == 0x18, "EcoCandidateNodeEntry::blockedPosition");
static_assert(offsetof(EcoCandidateNodeEntry::Buffer, entries) == 0x0C, "EcoCandidateNodeEntry::Buffer::entries");

} /* namespace engine::economyai */

#endif
