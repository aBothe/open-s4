/*
 * EcoSectorParent.hpp - the object passed as the first argument to the EcoSectorStorage constructor of EconomyAI.dll. It is
 * the EcoSectorAiObject (EcoSectorAiObject::Initialize passes itself to 0x1980B5E0, its only caller); this view names the
 * fields that the storage and its records read. +0x0C, +0x14, +0x18 and +0x20 are EcoSectorAiObject's partA, partC,
 * firstArgument (the IAIEcoManager of the exe) and value.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSECTORPARENT_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSECTORPARENT_HPP

#include <stddef.h>
#include <stdint.h>
#include "game/ecosector/IAIEcoManager.hpp"
#include "game/ai/sectors/IAISectorAI.hpp"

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
    /* +0x18: the eco manager of the exe; the records and the storage ask it about the map (its slots) */
    game::ecosector::IAIEcoManager *evaluatorObject;
    /* +0x1C: EcoSectorAiObject's secondArgument, the manager's slot 83: the sector AI (CAINormalSectorAI) that the eco manager
     * was made for */
    game::ai::sectors::IAISectorAI *sectorAi;
    /* +0x20: EcoSectorAiObject's value */
    int32_t value;

    /* 0x19811450 (slot 3 of the object's table 0x19816284; stdcall, ret 4; returns eax): the value at +0x20 */
    int32_t Value() const { return value; }
};

static_assert(offsetof(EcoSectorParent, key0C) == 0x0C, "EcoSectorParent::key0C");
static_assert(offsetof(EcoSectorParent, key14) == 0x14, "EcoSectorParent::key14");
static_assert(offsetof(EcoSectorParent, evaluatorObject) == 0x18, "EcoSectorParent::evaluatorObject");
static_assert(offsetof(EcoSectorParent, sectorAi) == 0x1C, "EcoSectorParent::sectorAi");
static_assert(offsetof(EcoSectorParent, value) == 0x20, "EcoSectorParent::value");

} /* namespace engine::economyai */

#endif
