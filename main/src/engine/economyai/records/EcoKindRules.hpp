/*
 * EcoKindRules.hpp - two free functions of EconomyAI.dll that belong to no class (stdcall, one argument: a kind number).
 * The meaning of the kind numbers is not known; the names are guesses from the tables in the listings.
 */
#ifndef S4R_ECONOMYAI_ECOKINDRULES_HPP
#define S4R_ECONOMYAI_ECOKINDRULES_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

/* 0x19806C00 (stdcall, one argument, ret 4; returns eax): kinds 0xE, 0xF, 0x10, 0x11 and 0x12 map to 7, 8, 6, 10 and 10
 * (a jump table at 0x19806C38, read with the DLL's image); every other value gives 0 (unsigned range check) */
int32_t KindNumber(int32_t kind);

/* 0x19805EA0 (stdcall, one argument, ret 4; returns al): true for the kinds 0xB, 0x20 and 0x25 */
uint8_t IsSelectedKind(int32_t kind);

/* hook thunks: keep the calling convention and the ret N of each original entry */
int32_t CC_STDCALL S4R_EcoKindRules_KindNumber(int32_t kind);
uint8_t CC_STDCALL S4R_EcoKindRules_IsSelectedKind(int32_t kind);

} /* namespace engine::economyai */

#endif
