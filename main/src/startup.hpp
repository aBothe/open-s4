/* startup.hpp - declarations of the start-up helpers in startup.cpp (called by WinMain and hooked) */
#ifndef S4R_STARTUP_HPP
#define S4R_STARTUP_HPP

#include "msvc6.h"

/* 0x582300 (cdecl; ret 0): shows Version.txt in a message box (hooked; WinMain calls it) */
void CC_CDECL S4R_ShowVersionTxt(void);
/* 0x581C90 (cdecl, no arguments; ret 0; returns al): the command-line handler EXTRACT:"file" (ExtractCommandLineFile.cpp) */
bool CC_CDECL S4R_ExtractCommandLineFile(void);
/* 0x582000 (cdecl, no arguments; ret 0): writes the lobby ini file %SYSTEMROOT%\Settlers4.ini (WriteLobbyIniFile.cpp) */
void CC_CDECL S4R_WriteLobbyIniFile(void);

#endif
