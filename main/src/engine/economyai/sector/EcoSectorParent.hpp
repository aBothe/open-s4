/*
 * EcoSectorParent.hpp - the object passed as the first argument to the EcoSectorStorage constructor of EconomyAI.dll (the
 * constructor is not ported yet). The class name is a guess: only the three fields the ported code reads are named; the
 * object's other fields are not known. The object's +0x18 is an object with a vtable whose slot 13 is called by
 * EcoSectorStorage::EvaluateRecords.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSECTORPARENT_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSECTORPARENT_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoSectorParent {
public:
    /* +0x00 .. +0x0B: not known */
    uint8_t unknown00[0x0C];
    /* +0x0C: copied to the owner's first dword by its constructor (meaning not known) */
    uint32_t key0C;
    /* +0x10 .. +0x13: not known */
    uint8_t unknown10[0x04];
    /* +0x14: copied to the owner's +0x28 by its constructor (meaning not known) */
    uint32_t key14;
    /* +0x18: the object whose vtable slot 13 is called for each record (EcoSectorStorage::EvaluateRecords); its class is not known */
    void *evaluatorObject;
};

static_assert(offsetof(EcoSectorParent, key0C) == 0x0C, "EcoSectorParent::key0C");
static_assert(offsetof(EcoSectorParent, key14) == 0x14, "EcoSectorParent::key14");
static_assert(offsetof(EcoSectorParent, evaluatorObject) == 0x18, "EcoSectorParent::evaluatorObject");

} /* namespace engine::economyai */

#endif
