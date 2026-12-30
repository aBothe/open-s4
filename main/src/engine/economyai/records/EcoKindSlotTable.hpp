/*
 * EcoKindSlotTable.hpp - the search of the seven EcoKindSlot objects by their key. The class name is a guess.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOKINDSLOTTABLE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOKINDSLOTTABLE_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoKindSlot;

class EcoKindSlotTable {
public:
    /* 0x1980D6D0 (stdcall, two arguments; ret 8; returns the index 0..6 of the first slot whose key equals value, else 7) */
    static uint32_t FindSlotIndex(const EcoKindSlot *slots, uint32_t value);
};

} /* namespace engine::economyai */

#endif
