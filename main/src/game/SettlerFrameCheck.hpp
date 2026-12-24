/* game/SettlerFrameCheck.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_SETTLERFRAMECHECK_HPP
#define S4R_SETTLERFRAMECHECK_HPP

#include "msvc6.h"

/* 0x4E0470 (cdecl; no arguments; ret 0; al = the result). The Gfx self test of the settler frame counts: every race 0..4, job
 * 1..0x16E and direction 0..5 is checked with S4R_GfxSettlerFrames. A count above 31 is reported for any job; a count other than
 * 0, 1 or 13 is reported for the jobs whose table name contains WALK. Each report is a BBSupportTracePrintF line. Returns false
 * when any report was made, or when the Gfx manager is not initialized (that one with a trace line). Free function. */
bool CC_CDECL S4R_CheckGfxSettlerFrames();

/* 0x4F31A0 (cdecl; one stack argument; plain ret): the name of a job index from the table at 0x5EA05C, "<INVALID>" for an index
 * of 0x16F or more. Free function. */
const char *CC_CDECL S4R_SettlerJobName(uint32_t job);

#endif
