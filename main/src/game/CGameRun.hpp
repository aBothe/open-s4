/* CGameRun.hpp - functions of CGameRun.cpp */
#pragma once

#include "msvc6.h"

/* CGameRun.cpp */
bool  CC_CDECL    S4R_GameRun_Run();                                                          /* 0x4e5030: one game tick */
void  CC_CDECL    S4R_UpdateCamera();                     /* 0x4e4bd0 */
bool  CC_CDECL    S4R_CheckPlayTimeReminder();            /* 0x4caf90 */
void  CC_CDECL    S4R_UpdatePlayerColors();               /* 0x4f0bc0 */
void  CC_THISCALL S4R_Stub_00476CF0(void *self, unsigned arg); /* 0x476cf0 */
