/*
 * EcoLimitSlots.hpp - stores one of the limit words of EconomyAI.dll's table at 0x198182D0 (4-byte rows). The owner of the table
 * is not known: the reader is EcoSectorStorage (its CollectKindSlotCells file names the table kTableLimits), so this stays a free
 * function. The selector maps to the rows 0, 1, 2, 3, 10 and 11 (the original's jump table at 0x19809CEC); other selectors
 * change nothing. The first argument of the original is not read.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOLIMITSLOTS_HPP
#define S4R_ENGINE_ECONOMYAI_ECOLIMITSLOTS_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine {
namespace economyai {

/* 0x19809C90 (stdcall, three arguments: ignored, selector, value; ret 0xC): selector 0..5 stores value in the limit row
 * (0, 1, 2, 3, 10, 11) of the table at 0x198182D0; selector above 5 does nothing. */
void StoreLimitSlot(uint32_t selector, int32_t value);

/* hook thunk (defined in EcoLimitSlots.cpp) */
void CC_STDCALL S4R_EcoLimitSlots_StoreLimitSlot(int32_t ignoredArgument, uint32_t selector, int32_t value);

} /* namespace economyai */
} /* namespace engine */

#endif
