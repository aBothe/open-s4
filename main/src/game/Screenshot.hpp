/* Screenshot.hpp - functions of Screenshot.cpp */
#pragma once

#include "msvc6.h"

void *CC_CDECL    S4R_GrabScreen(void *buffer, BITMAPINFO *info, int *width, UINT *height, int bpp, char flipped); /* 0x4e0a90 (game/Screenshot.cpp) */
void  CC_CDECL    S4R_SaveScreenshot();                                                       /* 0x4e0660 (game/Screenshot.cpp) */
void  CC_CDECL    S4R_SaveJpegScreenshot(msvc6::MsvcString name);                           /* 0x4e0800 (game/Screenshot.cpp) */
