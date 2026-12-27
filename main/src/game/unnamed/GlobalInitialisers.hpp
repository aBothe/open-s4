/* game/unnamed/GlobalInitialisers.hpp - four small static initialisers of globals (no owner class is known for the first two;
 * the last two are the text scroller object at 0xA09518 and the CD-check object at 0xA325AC).
 *   0x4F0810 and 0x4F0830: entries of a static table; each stores -1 into two dwords (0x7B93F8 and 0x7B93FC; 0x7C5408 and
 *            0x7C540C) and returns -1 in eax (the bodies are at 0x4F0820 and 0x4F0840, which the entries jump to).
 *   0x581BE0: calls 0x4E3A20 (thiscall, one argument, ret 4) on the object 0xA325AC with the string "F_NO_CD_FND" (0x6545B0).
 *   0x52FB30: calls CTextScroller::Init (0x572750) on the object 0xA09518 with (7, 3, 7, 0x0E, 7).
 * All four are plain cdecl functions without arguments. */
#ifndef S4R_GAME_UNNAMED_GLOBALINITIALISERS_HPP
#define S4R_GAME_UNNAMED_GLOBALINITIALISERS_HPP

#include "msvc6.h"

/* 0x4F0810 (cdecl, no arguments; ret 0; returns -1 in eax) */
int32_t CC_CDECL S4R_NegativeOnePair_4F0810(void);
/* 0x4F0830 (cdecl, no arguments; ret 0; returns -1 in eax) */
int32_t CC_CDECL S4R_NegativeOnePair_4F0830(void);
/* 0x581BE0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_NoCdFndInit_581BE0(void);
/* 0x52FB30 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_TextScrollerInit_52FB30(void);

#endif
