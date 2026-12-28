/* ReleaseStubs_Sweep5.hpp - two free functions of the release build. No class owns them (their callers and data give no
 * owner), so they are not members. 0x4B7940 is an empty routine that the game's init at 0x485F00 calls once. 0x4B79F0 returns
 * the text "Not supported in release builds!", which no caller in the image reads. */
#ifndef S4R_GAME_RELEASESTUBS_SWEEP5_HPP
#define S4R_GAME_RELEASESTUBS_SWEEP5_HPP

#include "msvc6.h"

/* 0x4B7940 (cdecl, one argument that is not read; plain ret; no result) */
void CC_CDECL S4R_EmptyCdeclStub4B7940(int32_t);

/* 0x4B79F0 (no arguments; plain ret; returns eax = the address of the text "Not supported in release builds!") */
CC_CDECL const char *S4R_NotSupportedInReleaseText4B79F0();

#endif
