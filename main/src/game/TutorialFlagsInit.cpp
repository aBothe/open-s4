/*
 * TutorialFlagsInit.cpp - the tutorial flag setup of 0x4BC700. The globals are the tutorial's (0x7B4298 .. 0x7B42A4 and the flag
 * table 0x7B4120, see CTutorial.hpp); the bit clears below act on dwords of that flag table.
 */
#include "msvc6.h"
#include "engine/ForBuild.hpp"
#include "game/CTutorial.hpp"
#include "game/TutorialFlagsInit.hpp"

/* the second word of the state (0x7B429C) gets 0x10 | 0x20 | 0x2000000 */
#define TUTORIAL_STATE_WORD1_VALUE 0x02000030u
/* the flag words whose bits are cleared (dwords of the flag table): 0x7B416C clears bits 2, 3 and 4; 0x7B419C bits 29 to 31;
   0x7B41A4 bits 14 to 16; 0x7B4194 bit 2; 0x7B41F4 bits 15 and 16 */

/* 0x4BC700 (cdecl, no arguments; ret 0). The original order: the state words, the table, the second state word, the flag word,
   the five SetFlag22 calls (flags 4, 6, 9, 14 and 15), then the bit clears. The eax the original leaves is the value stored to
   0x7B41F4. */
uint32_t CC_CDECL S4R_TutorialFlagsInit_4BC700(void)
{
    CTutorial::StateWord0() = 0;
    /* the flag table: 0x5D dwords in 2.50.1516, 0x5C in 2.50.1508 (CTutorial::FlagDword), all bits set by the original (rep stosd with -1) */
    const uint32_t flagTableCount = engine::ForBuild<uint32_t>(0x5Du, 0x5Cu);
    for (uint32_t k = 0; k < flagTableCount; ++k)
        CTutorial::FlagDword(k) = 0xFFFFFFFFu;
    CTutorial::StateWord1() = TUTORIAL_STATE_WORD1_VALUE;
    CTutorial::StateWord2() = 0;
    CTutorial::FlagWord() = 0;

    CTutorial::SetFlag22(4);
    CTutorial::SetFlag22(6);
    CTutorial::SetFlag22(9);
    CTutorial::SetFlag22(0xE);
    CTutorial::SetFlag22(0xF);

    uint32_t flagDword19Cleared = CTutorial::FlagDword(19);
    flagDword19Cleared &= ~0x1Cu;
    CTutorial::FlagDword(19) = flagDword19Cleared;

    const uint32_t flagDword31Cleared = CTutorial::FlagDword(31) & 0x1FFFFFFFu;
    CTutorial::FlagDword(31) = flagDword31Cleared;

    const uint32_t flagDword33Cleared = CTutorial::FlagDword(33) & ~0x0001C000u;
    CTutorial::FlagDword(33) = flagDword33Cleared;

    CTutorial::FlagDword(29) &= ~0x4u;

    const uint32_t flagDword53Cleared = CTutorial::FlagDword(53) & ~0x00018000u;
    CTutorial::FlagDword(53) = flagDword53Cleared;
    return flagDword53Cleared;
}
