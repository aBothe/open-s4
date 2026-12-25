/* game/NoOp4423E0.cpp - the original 0x4423E0: ret 8. It does nothing; the two stack arguments are removed by the ret. */
#include "game/NoOp4423E0.hpp"

/* 0x4423E0 (two stack arguments; ret 8): nothing to do */
void CC_STDCALL S4R_NoOp_4423E0(uint32_t a, uint32_t b)
{
    (void)a;
    (void)b;
}
