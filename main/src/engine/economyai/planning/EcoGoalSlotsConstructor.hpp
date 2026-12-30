/*
 * EcoGoalSlotsConstructor.hpp - the constructor 0x19802F30 of EcoGoalSlots. A class of its own only so that the constructor
 * has a file apart from the other EcoGoalSlots code; it belongs into EcoGoalSlots.
 */
#ifndef S4R_ECONOMYAI_ECOGOALSLOTSCONSTRUCTOR_HPP
#define S4R_ECONOMYAI_ECOGOALSLOTSCONSTRUCTOR_HPP

#include "msvc6.h"
#include "engine/economyai/planning/EcoGoalSlots.hpp"

namespace engine::economyai {

class EcoGoalSlotsConstructor {
public:
    /* 0x19802F30 (thiscall, no arguments; ret 0; returns this) */
    static EcoGoalSlots *Construct(EcoGoalSlots *slots);
};

EcoGoalSlots *CC_THISCALL S4R_EcoGoalSlots_Construct(EcoGoalSlots *self);

} /* namespace engine::economyai */

#endif
