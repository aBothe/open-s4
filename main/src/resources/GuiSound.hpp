/* GuiSound.hpp - the sounds of the GUI */
#pragma once

#include "msvc6.h"

/* resources/GuiSound.cpp and resources/CSoundManager.cpp */
void     CC_CDECL S4R_PlayGuiSound(int sound, int flag); /* 0x57d390 (resources/GuiSound.cpp) */
void  CC_CDECL    S4R_GuiSound(int which);                                                    /* 0x5723d0: 0 hover off, 1 hover on, 2 click, ... */
