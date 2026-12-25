/* game/NoOp4423E0.hpp - the one-instruction stub of 0x4423E0 (ret 8: two stack arguments, nothing else). Its only caller is 0x43D0CD. */
#ifndef S4R_GAME_NOOP4423E0_HPP
#define S4R_GAME_NOOP4423E0_HPP

#include "msvc6.h"

/* 0x4423E0 (two stack arguments; ret 8; the caller 0x43D0CD cleans nothing else; no return value) */
void CC_STDCALL S4R_NoOp_4423E0(uint32_t a, uint32_t b);

#endif
