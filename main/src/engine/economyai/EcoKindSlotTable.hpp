/*
 * EcoKindSlotTable.hpp - seven slots of 0x204 bytes, the first at +0x1F4 of an eco sector object of EconomyAI.dll, whose
 * first dword is the key. The class name is a guess (the sector object's layout is not known beyond these offsets).
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOKINDSLOTTABLE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOKINDSLOTTABLE_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoKindSlotTable {
public:
    /* 0x1980D6D0 (stdcall, two arguments; ret 8; returns the index 0..6 of the first slot whose key equals value, else 7) */
    static uint32_t FindSlotIndex(uint8_t *sector, uint32_t value);
};

/* hook thunk of EcoKindSlotTable::FindSlotIndex (0x1980D6D0) */
uint32_t CC_STDCALL S4R_EcoKindSlotTable_FindSlotIndex(uint8_t *sector, uint32_t value);

} /* namespace engine::economyai */

#endif
