/*
 * EcoPointEntryVector.hpp - a VC6 std::vector of EcoPointEntry as the eco manager fills it (game::ecosector::CEcoTripleList
 * seen from EconomyAI.dll). The buffer is freed with the DLL's operator delete.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOPOINTENTRYVECTOR_HPP
#define S4R_ENGINE_ECONOMYAI_ECOPOINTENTRYVECTOR_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/economyai/planning/EcoPointEntry.hpp"

namespace engine::economyai {

struct EcoPointEntryVector {
    uint8_t allocator;              /* +0x00: the allocator object */
    uint8_t unknownAt01[3];
    EcoPointEntry *begin;           /* +0x04 */
    EcoPointEntry *end;             /* +0x08 */
    EcoPointEntry *capacityEnd;     /* +0x0C */

    /* the original's "begin != 0 and count != 0" test */
    bool IsNonEmpty() const { return begin != nullptr && end - begin != 0; }
};

static_assert(offsetof(EcoPointEntryVector, begin) == 0x04, "EcoPointEntryVector::begin");
static_assert(offsetof(EcoPointEntryVector, end) == 0x08, "EcoPointEntryVector::end");
static_assert(sizeof(EcoPointEntryVector) == 0x10, "EcoPointEntryVector size");

} /* namespace engine::economyai */

#endif
