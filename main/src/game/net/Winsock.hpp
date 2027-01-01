/* Winsock.hpp - functions of Winsock.cpp */
#pragma once

#include "msvc6.h"

bool  CC_CDECL    S4R_HasWinsock2();                                                          /* 0x57e5d0 (game/net/Winsock.cpp) */
/* game/net/Winsock.cpp: FreeLibrary of the Winsock handle (0x57e9a0), called by CGameStateHandler::Shutdown */
void  CC_CDECL    S4R_UnloadWinsock();
