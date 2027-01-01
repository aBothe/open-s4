/* CStateGame_Render.hpp - functions of CStateGame_Render.cpp */
#pragma once

#include "msvc6.h"

struct SGfxColor;
struct SGfxObjectInfo;

/* the map callbacks of the graphics engine */
SGfxObjectInfo *CC_FASTCALL S4R_GfxObjectInfo(unsigned id, int unused);                       /* 0x476d00 */
SGfxColor      *CC_FASTCALL S4R_GfxMiniMapColor(unsigned cell);                               /* 0x402dd0 */
void            CC_FASTCALL S4R_GfxIconSelect(int list);                                      /* 0x402f20 */
uint8_t         CC_FASTCALL S4R_GfxIconGet(unsigned key);                                     /* 0x402f30 */
int             CC_FASTCALL S4R_GfxOwnerId(int cell);                                         /* 0x402f90 */
