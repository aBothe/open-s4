/*
 * TutorialFlagsInit.hpp - the tutorial flag setup of 0x4BC700 (the caller and its meaning are not named)
 */
#ifndef S4R_TUTORIALFLAGSINIT_HPP
#define S4R_TUTORIALFLAGSINIT_HPP

#include "msvc6.h"

/* 0x4BC700 (cdecl, no arguments; ret 0): the state words and the 0x5D-dword flag table (0x7B4120) are set to their start values,
   five flags are set through CTutorial::SetFlag22, and the bits of four game words are cleared. Returns the value the original
   leaves in eax (the last word it stores, 0x7B41F4). Hook entry point. */
uint32_t CC_CDECL S4R_TutorialFlagsInit_4BC700(void);

#endif
