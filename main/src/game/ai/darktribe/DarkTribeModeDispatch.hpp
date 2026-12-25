/* game/ai/darktribe/DarkTribeModeDispatch.hpp - the hook entry of 0x581260 (DarkTribeModeDispatch.cpp). */
#ifndef S4R_GAME_AI_DARKTRIBE_DARKTRIBEMODEDISPATCH_HPP
#define S4R_GAME_AI_DARKTRIBE_DARKTRIBEMODEDISPATCH_HPP

#include "msvc6.h"

/* 0x581260 (stdcall, two stack arguments x and y; ret 8): when the live Dark Tribe AI object (0x7D2814) exists, its block
   query is chosen by the mode global 0xA325A4 (mode 1..5 pick one of the five CAIDarkTribe block functions with (x, y));
   returns the value of that function in eax. Returns 0 when there is no object. */
int32_t CC_STDCALL S4R_DarkTribeDispatchByMode_581260(int32_t x, int32_t y);

#endif
