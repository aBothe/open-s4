/* CGameStateHandler_Render.hpp - functions of CGameStateHandler_Render.cpp */
#pragma once

#include "msvc6.h"
#include "engine/ScreenMode.hpp"
#include "engine/GraphicsFlags.hpp"

void     CC_CDECL S4R_CountResolutions();           /* 0x4e9060 (CGameStateHandler_Render.cpp) */
/* CGameStateHandler_Render.cpp */
bool  CC_CDECL    S4R_InitGfxEngine();                                                        /* 0x4ec130 */
bool  CC_CDECL    S4R_SetupRenderConfig(bool rebuild, bool allowGuiMode);                     /* 0x4ec270 */
bool  CC_CDECL    S4R_InitGfxManager();                                                       /* 0x4ec900 */
bool  CC_CDECL    S4R_CheckGfxMode(engine::ScreenMode::Id mode);                                                 /* 0x4ecbc0 */
bool  CC_CDECL    S4R_SetGuiGfxMode(engine::ScreenMode::Id mode);                                                /* 0x4ecc90 */
bool  CC_CDECL    S4R_CheckGfxFlags(GraphicsFlags flags);                                                /* 0x4ecc00 */
bool  CC_CDECL    S4R_CheckGfxFirstByte(uint32_t firstByteValue);                                                /* 0x4ecc40 */
void  CC_CDECL    S4R_SetWindowStyles();                                                      /* 0x4ed2b0 */
