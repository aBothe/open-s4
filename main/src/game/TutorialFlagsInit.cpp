/*
 * TutorialFlagsInit.cpp - the tutorial flag setup of 0x4BC700. The globals are the tutorial's (0x7B4298 .. 0x7B42A4 and 0x7B4120,
 * see CTutorial.hpp) and four game words; their owners are not named, so they are read through GAME_VAR here.
 */
#include "msvc6.h"
#include "game/CTutorial.hpp"
#include "game/TutorialFlagsInit.hpp"

/* the flag table: 0x5D dwords at 0x7B4120, all bits set by the original (rep stosd with -1) */
#define TUTORIAL_FLAG_TABLE_ADDR   0x007B4120u
#define TUTORIAL_FLAG_TABLE_COUNT  0x5Du
/* the second word of the state (0x7B429C) gets 0x10 | 0x20 | 0x2000000 */
#define TUTORIAL_STATE_WORD1_VALUE 0x02000030u
/* the game words whose bits are cleared: 0x7B416C clears bits 2, 3 and 4; 0x7B419C bits 29 to 31; 0x7B41A4 bits 14 to 16;
   0x7B4194 bit 2; 0x7B41F4 bits 15 and 16 */
#define GAME_WORD_416C_ADDR 0x007B416Cu
#define GAME_WORD_419C_ADDR 0x007B419Cu
#define GAME_WORD_41A4_ADDR 0x007B41A4u
#define GAME_WORD_4194_ADDR 0x007B4194u
#define GAME_WORD_41F4_ADDR 0x007B41F4u

/* 0x4BC700 (cdecl, no arguments; ret 0). The original order: the state words, the table, the second state word, the flag word,
   the five SetFlag22 calls (flags 4, 6, 9, 14 and 15), then the bit clears. The eax the original leaves is the value stored to
   0x7B41F4. */
uint32_t CC_CDECL S4R_TutorialFlagsInit_4BC700(void)
{
    CTutorial::StateWord0() = 0;
    uint32_t *const table = reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(TUTORIAL_FLAG_TABLE_ADDR));
    for (uint32_t k = 0; k < TUTORIAL_FLAG_TABLE_COUNT; ++k)
        table[k] = 0xFFFFFFFFu;
    CTutorial::StateWord1() = TUTORIAL_STATE_WORD1_VALUE;
    CTutorial::StateWord2() = 0;
    CTutorial::FlagWord() = 0;

    CTutorial::SetFlag22(4);
    CTutorial::SetFlag22(6);
    CTutorial::SetFlag22(9);
    CTutorial::SetFlag22(0xE);
    CTutorial::SetFlag22(0xF);

    uint32_t word416C = GAME_VAR(uint32_t, GAME_WORD_416C_ADDR);
    word416C &= ~0x1Cu;
    GAME_VAR(uint32_t, GAME_WORD_416C_ADDR) = word416C;

    const uint32_t word419C = GAME_VAR(uint32_t, GAME_WORD_419C_ADDR) & 0x1FFFFFFFu;
    GAME_VAR(uint32_t, GAME_WORD_419C_ADDR) = word419C;

    const uint32_t word41A4 = GAME_VAR(uint32_t, GAME_WORD_41A4_ADDR) & ~0x0001C000u;
    GAME_VAR(uint32_t, GAME_WORD_41A4_ADDR) = word41A4;

    GAME_VAR(uint32_t, GAME_WORD_4194_ADDR) &= ~0x4u;

    const uint32_t word41F4 = GAME_VAR(uint32_t, GAME_WORD_41F4_ADDR) & ~0x00018000u;
    GAME_VAR(uint32_t, GAME_WORD_41F4_ADDR) = word41F4;
    return word41F4;
}
