/* game/states/Dialog1EControls.hpp - the routine 0x567CC0 of dialog 0x1E (see Dialog1EControls.cpp). */
#ifndef S4R_DIALOG1ECONTROLS_HPP
#define S4R_DIALOG1ECONTROLS_HPP

#include "game/InGameDialogState.hpp"
#include "s4.h"

void CC_CDECL S4R_Dialog1EControls(void); /* 0x567CC0 (cdecl, no arguments; ret 0) */

namespace Dialog1EControls {

/* 0x00A30CB8 */
inline uint32_t &Selection() { return ::game::InGameDialogState::Instance().dialog1ESelection; }

} /* namespace Dialog1EControls */

#endif
