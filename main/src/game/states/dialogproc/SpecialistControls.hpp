/* game/states/dialogproc/SpecialistControls.hpp - the routine 0x567CC0 of dialog 0x1E (see SpecialistControls.cpp). */
#pragma once

#include "game/InGameDialogState.hpp"
#include "msvc6.h"

void CC_CDECL S4R_SpecialistControls(void); /* 0x567CC0 (cdecl, no arguments; ret 0) */

namespace SpecialistControls {

/* 0x00A30CB8 */
inline uint32_t &Selection() { return ::game::InGameDialogState::Instance().dialog1ESelection; }

} /* namespace SpecialistControls */
