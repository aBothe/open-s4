/*
 * EcoKindRules.hpp - a free function of EconomyAI.dll that belongs to no class (stdcall, one argument: a kind number).
 * The meaning of the kind numbers is not known; the name is a guess from the listing.
 */
#ifndef S4R_ECONOMYAI_ECOKINDRULES_HPP
#define S4R_ECONOMYAI_ECOKINDRULES_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

/* 0x19805EA0 (stdcall, one argument, ret 4; returns al): true for the kinds 0xB, 0x20 and 0x25 */
uint8_t IsSelectedKind(int32_t kind);

/* hook thunk: keeps the calling convention and the ret N of the original entry */
uint8_t CC_STDCALL S4R_EcoKindRules_IsSelectedKind(int32_t kind);

} /* namespace engine::economyai */

#endif
