/* startup.hpp - declarations of the start-up helpers in startup.cpp (called by WinMain and hooked) */
#pragma once

#include "msvc6.h"

/* 0x582300 (cdecl; ret 0): shows Version.txt in a message box (hooked; WinMain calls it) */
void CC_CDECL S4R_ShowVersionTxt(void);
/* 0x581C90 (cdecl, no arguments; ret 0; returns al): the command-line handler EXTRACT:"file" (ExtractCommandLineFile.cpp) */
bool CC_CDECL S4R_ExtractCommandLineFile(void);
/* 0x582000 (cdecl, no arguments; ret 0): writes the lobby ini file %SYSTEMROOT%\Settlers4.ini (WriteLobbyIniFile.cpp) */
void CC_CDECL S4R_WriteLobbyIniFile(void);

namespace resources { class CTextManager; }

/* startup.cpp */
bool  CC_FASTCALL S4R_GetFileVersion(const char *path, DWORD *pMS, DWORD *pLS);              /* 0x583710 */
bool  CC_CDECL    S4R_IsDirectory(const char *path);                                          /* 0x5836e0 */
void  CC_CDECL    S4R_FixupWorkingDirectory();                                                /* 0x583500 */
void  CC_CDECL    S4R_FormatModuleBuildDate(char *buf, int size, HMODULE module);             /* 0x583650 */
void  CC_CDECL    S4R_ReadSerialNumber();                                                     /* 0x583480 */
bool  CC_CDECL    S4R_ParseCommandLine(bool keepProgramName);                                 /* 0x583280 */
int   CC_CDECL    S4R_CountCommandLineArgs(const char *cmdLine);                              /* 0x5833c0 */
void  CC_CDECL    S4R_FreeCommandLine();                                                      /* 0x583440 */
bool  CC_CDECL    S4R_CheckSystem(bool traceInfo);                                            /* 0x4e2a70 */
void  CC_CDECL    S4R_ClearReadOnly(const char *dir, const char *pattern);                    /* 0x583090 */
void  CC_CDECL    S4R_ClearReadOnlyGfxFiles();                                                /* 0x583060 */
void  CC_CDECL    S4R_CreateEventEngine();                                                    /* 0x583170 */
int   CC_CDECL    S4R_GetSystemLanguage();                                                    /* 0x5825a0 */
bool  CC_CDECL    S4R_RegisterLibraries();                                                    /* 0x4ec100 */
resources::CTextManager *CC_CDECL S4R_CreateTextManager(int language);                                   /* 0x4f5650 */
ATOM  CC_CDECL    S4R_RegisterWindowClass(HINSTANCE hInstance);                               /* 0x581c00 */
bool  CC_CDECL    S4R_RegisterConfigTables();                                                 /* 0x4ebd70 */
void  CC_CDECL    S4R_ApplyConfigOverrides();                                                 /* 0x4e8ff0 */
