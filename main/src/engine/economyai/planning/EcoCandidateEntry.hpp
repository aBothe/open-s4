/*
 * EcoCandidateEntry.hpp - a 0x18-byte record of EconomyAI.dll with no vtable: a node list in its first 0x0C bytes followed by
 * three dwords. The class name is a guess (it is the object 0x19801220 creates with new(0x18) and passes on, and that
 * EcoOwnerNode owns at +0x14). The constructor (0x19802110) writes the list count as 1, not 0 as EcoNodeList::Construct does;
 * the meaning of that is not known. The three dwords after the list are named by position.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOCANDIDATEENTRY_HPP
#define S4R_ENGINE_ECONOMYAI_ECOCANDIDATEENTRY_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNodeList.hpp"

namespace engine {
namespace economyai {

class EcoCandidateEntry {
public:
    /* 0x19802110 (thiscall, no arguments; ret 0). The destructor body 0x19802130 is empty: the class has none. */
    EcoCandidateEntry();

    EcoNodeList nodes;   /* +0x00: the list part (head, count, cursor); the constructor writes count 1 */
    int32_t value0C;     /* +0x0C: set to 0 by the constructor */
    int32_t value10;     /* +0x10: set to 1 by the constructor */
    int32_t value14;     /* +0x14: set to 0 by the constructor */
};

static_assert(offsetof(EcoCandidateEntry, nodes) == 0x00, "EcoCandidateEntry::nodes");
static_assert(offsetof(EcoCandidateEntry, value0C) == 0x0C, "EcoCandidateEntry::value0C");
static_assert(offsetof(EcoCandidateEntry, value10) == 0x10, "EcoCandidateEntry::value10");
static_assert(offsetof(EcoCandidateEntry, value14) == 0x14, "EcoCandidateEntry::value14");
static_assert(sizeof(EcoCandidateEntry) == 0x18, "EcoCandidateEntry size");

} /* namespace economyai */
} /* namespace engine */

#endif
