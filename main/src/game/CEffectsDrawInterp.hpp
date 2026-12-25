/*
 * CEffectsDrawInterp.hpp - the draw handler of 0x4A2A90 (a CEffects kind that is not named yet)
 */
#ifndef S4R_CEFFECTSDRAWINTERP_HPP
#define S4R_CEFFECTSDRAWINTERP_HPP

#include "msvc6.h"
#include "game/CEffects.hpp"

/* 0x4A2A90 (fastcall: the entry in ecx, the output object in edx, one stack argument, the age; ret 4): the frame is
   (frameTicks + age) modulo frameCount, drawn by GfxGetResourceImage; flag 0x80; the position is interpolated from the screen
   offsets (+0x20, +0x24) to the target screen offsets (+0x28, +0x2C) over spanOrLevel, with the age clamped to spanOrLevel;
   byte 0xC0 at +0x2C9. Hook entry point of the draw table. */
void CC_FASTCALL S4R_CEffects_Draw_Interp_4A2A90(game::CEffects::Entry *self, void *out, uint32_t age);

#endif
