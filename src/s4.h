/*
 * s4.h - address map of S4_Main.exe (Settlers IV Gold, file timestamp 3F8BE5BB, 2003-10-14)
 *
 * Everything listed here still lives in the original executable: global
 * variables, imports, and the functions that have NOT been rebuilt (they keep
 * their Ghidra-style names, FUN_xxxxxxxx, where their purpose is unknown).
 * The rebuilt functions are declared at the bottom (prefix S4R_).
 */
#ifndef S4R_S4_H
#define S4R_S4_H

#include "msvc6.h"

#define S4_MAIN_TIMESTAMP 0x3F8BE5BBu

/* ===================================================================== */
/* Imports of S4_Main.exe (IAT slots)                                     */
/* ===================================================================== */

/* MSVCRT.DLL - called through the game's IAT so the game's CRT state is used */
typedef struct MsvcTm { int sec, min, hour, mday, mon, year, wday, yday, isdst; } MsvcTm;
#define crt_sprintf    ((int (CC_CDECL *)(char *, const char *, ...))IAT_PTR(0x005C1780))
#define crt_snprintf   ((int (CC_CDECL *)(char *, size_t, const char *, ...))IAT_PTR(0x005C1770))
#define crt_vsnprintf  ((int (CC_CDECL *)(char *, size_t, const char *, va_list))IAT_PTR(0x005C1774))
#define crt_splitpath  ((void (CC_CDECL *)(const char *, char *, char *, char *, char *))IAT_PTR(0x005C1748))
#define crt_controlfp  ((unsigned (CC_CDECL *)(unsigned, unsigned))IAT_PTR(0x005C1758))
#define crt_srand      ((void (CC_CDECL *)(unsigned))IAT_PTR(0x005C16E0))
#define crt_getcwd     ((char *(CC_CDECL *)(char *, int))IAT_PTR(0x005C16D8))
#define crt_chdir      ((int (CC_CDECL *)(const char *))IAT_PTR(0x005C16DC))
#define crt_stricmp    ((int (CC_CDECL *)(const char *, const char *))IAT_PTR(0x005C161C))
#define crt_gmtime     ((MsvcTm * (CC_CDECL *)(const int32_t *))IAT_PTR(0x005C16D4))
#define crt_malloc     ((void *(CC_CDECL *)(size_t))IAT_PTR(0x005C16CC))
#define crt_free       ((void (CC_CDECL *)(void *))IAT_PTR(0x005C16D0))
/* operator new / operator delete (the game's thunks into MSVCRT) */
#define game_new       ((void *(CC_CDECL *)(size_t))0x005B0242)
#define game_delete    ((void (CC_CDECL *)(void *))0x005AFEF6)

/* BB_SUPPORT.DLL (Blue Byte support library: tracing, crash handling) */
#define BBSupportSetErrorHandlingMode             ((void (CC_STDCALL *)(int))IAT_PTR(0x005C1040))
#define BBSupportOpenTraceFile                    ((void (CC_STDCALL *)(int, const char *))IAT_PTR(0x005C1024))
#define BBSupportSmartOpenTraceFile               ((void (CC_STDCALL *)(const char *, const char *))IAT_PTR(0x005C1018))
#define BBSupportTracePrint                       ((void (CC_STDCALL *)(unsigned, const char *))IAT_PTR(0x005C104C))
#define BBSupportTracePrintF                      ((void (CC_CDECL *)(unsigned, const char *, ...))IAT_PTR(0x005C1064))
#define BBSupportLoadDbgHelpDll                   ((int (CC_STDCALL *)(int))IAT_PTR(0x005C101C))
#define BBSupportActivateUnhandledExceptionFilter ((void (CC_STDCALL *)(void))IAT_PTR(0x005C1020))
#define BBSupportActivateNewHandler               ((void (CC_STDCALL *)(void))IAT_PTR(0x005C1028))
#define BBSupportActivateDbgReportHook            ((void (CC_STDCALL *)(void))IAT_PTR(0x005C102C))
#define BBSupportTraceDumpModules                 ((void (CC_STDCALL *)(void))IAT_PTR(0x005C1030))
#define BBSupportIsDevelopmentMachine             ((bool (CC_STDCALL *)(void))IAT_PTR(0x005C1048))
#define BBSupportDllVersionString                 ((const char *(CC_CDECL *)(void))IAT_PTR(0x005C1034))
#define BBSupportGetModuleTimeDateStamp           ((int32_t (CC_STDCALL *)(void *))IAT_PTR(0x005C103C))

/* EVENTENGINE.DLL - IEventEngine members are __stdcall with `this` pushed first */
#define GetEvnInterfaceVersion         ((int (CC_STDCALL *)(void))IAT_PTR(0x005C1098))
#define IEventEngine_ctor              ((void *(CC_THISCALL *)(void *))IAT_PTR(0x005C10B8))
#define IEventEngine_GetEventFunction  ((WNDPROC (CC_STDCALL *)(void *))IAT_PTR(0x005C10B4))
#define IEventEngine_SetGuiEventProc   ((void (CC_STDCALL *)(void *, void *))IAT_PTR(0x005C10BC))
#define IEventEngine_RegisterHandle    ((bool (CC_STDCALL *)(void *, void *))IAT_PTR(0x005C10C0))
#define EVENTENGINE_INTERFACE_VERSION  5

/* GUIENGINE2.DLL / GFXENGINE.DLL */
#define GuiEngine2_EventProc           IAT_PTR(0x005C125C) /* bool __stdcall (SEventStruct&) */
#define IGuiEngine_dtor                ((void (CC_THISCALL *)(void *))IAT_PTR(0x005C1250))
#define IGfxEngine_dtor                ((void (CC_THISCALL *)(void *))IAT_PTR(0x005C11E8))
#define IGfxEngine_IsGfxEngineRebuilded ((bool (CC_STDCALL *)(void *))IAT_PTR(0x005C11EC))
#define GetGuiInterfaceVersion         ((unsigned (CC_STDCALL *)(void))IAT_PTR(0x005C129C))
#define IGuiEngine_ctor                ((void *(CC_THISCALL *)(void *))IAT_PTR(0x005C123C))
#define IGuiEngine_Init                ((bool (CC_STDCALL *)(void *, void *, void *, void *, int, void *, int))IAT_PTR(0x005C12A8))
#define IGuiEngine_Resize              ((void (CC_STDCALL *)(void *, int, int, int, int))IAT_PTR(0x005C12BC))
#define IGuiEngine_SetText             ((bool (CC_STDCALL *)(void *, int, int, const char *))IAT_PTR(0x005C127C))
#define IGuiEngine_SetControlVisibility ((bool (CC_STDCALL *)(void *, int, int, bool))IAT_PTR(0x005C124C))
#define IGuiEngine_SetImages           ((bool (CC_STDCALL *)(void *, int, int, int, int))IAT_PTR(0x005C1294))
#define IEventEngine_SendAMessage      ((bool (CC_STDCALL *)(void *, void *))IAT_PTR(0x005C10A4))
#define IEventEngine_DispatchSystemMessages ((bool (CC_STDCALL *)(void *))IAT_PTR(0x005C10C8))
#define CEvn_Event_vftable             IAT_PTR(0x005C10A8)
#define ISoundEngine_Perform           ((void (CC_STDCALL *)(void *))IAT_PTR(0x005C1864))
#define crt_rand                       ((int (CC_CDECL *)(void))IAT_PTR(0x005C1784))
#define crt_strstr                     ((char *(CC_CDECL *)(const char *, const char *))IAT_PTR(0x005C169C))
#define crt_exit                       ((void (CC_CDECL *)(int))IAT_PTR(0x005C1768))
#define crt_wcstombs                   ((size_t (CC_CDECL *)(char *, const wchar_t *, size_t))IAT_PTR(0x005C1728))
#define MsvcString_Nullstr             ((const char *)IAT_PTR(0x005C1478))    /* "" used when a std::string has no buffer */
#define MsvcWString_Nullstr            ((const wchar_t *)IAT_PTR(0x005C14D8))
#define MSVCP60_CtorAlloc              ((MsvcString * (CC_THISCALL *)(MsvcString *, const void *))IAT_PTR(0x005C1568))
#define IGfxEngine_IsGuiMode           ((bool (CC_STDCALL *)(void *))IAT_PTR(0x005C11E0))
#define IGfxEngine_SetCursorShape      ((void (CC_STDCALL *)(void *, bool, int))IAT_PTR(0x005C11A4))
#define IGfxEngine_RenderFrame         ((bool (CC_STDCALL *)(void *, bool, bool))IAT_PTR(0x005C1168))
#define IGfxEngine_ShowFrame           ((bool (CC_STDCALL *)(void *))IAT_PTR(0x005C116C))
#define IGuiEngine_RenderGui           ((bool (CC_STDCALL *)(void *))IAT_PTR(0x005C12A0))
#define IGuiEngine_OpenDialog          ((bool (CC_STDCALL *)(void *, int, void *))IAT_PTR(0x005C12AC))
#define IGuiEngine_CloseDialog         ((bool (CC_STDCALL *)(void *, int))IAT_PTR(0x005C12B4))
#define IGuiEngine_SetTooltip          ((bool (CC_STDCALL *)(void *, const char *))IAT_PTR(0x005C1284))
#define IGuiEngine_EnableControl       ((bool (CC_STDCALL *)(void *, int, int, bool))IAT_PTR(0x005C1298))
#define IGuiEngine_SelectControl       ((bool (CC_STDCALL *)(void *, int, int, bool))IAT_PTR(0x005C12B8))
#define IGuiEngine_SetEditProperties   ((bool (CC_STDCALL *)(void *, int, int, uint8_t, uint8_t))IAT_PTR(0x005C1278))
/* text of a language text id (CTextManager vfunc 1) */
#define TextManager_GetText(tm, id)    ((const char *(CC_THISCALL *)(void *, int))VFUNC(tm, 1))(tm, id)

/* ===================================================================== */
/* Global variables                                                       */
/* ===================================================================== */
#define g_hInstance             GAME_VAR(HINSTANCE, 0x00A325A8)
#define g_versionString         ((char *)0x00A325B0)          /* char[100] */
#define g_serialNumber          ((char *)0x00A32618)          /* char[100], HKLM ...\Settlers4\SerialNumber */
#define g_argv                  GAME_VAR(char **, 0x00A3267C)
#define g_buildDate             ((char *)0x00A32680)          /* char[16], "MMDDhhmm" from PE timestamp */
#define g_argc                  GAME_VAR(unsigned, 0x00A32690)
#define g_versionMajor          GAME_VAR(unsigned, 0x00A32694)
#define g_versionMinor          GAME_VAR(unsigned, 0x00A32698)
#define g_versionBuild          GAME_VAR(unsigned, 0x00A3269C)
#define g_displayValue0         GAME_VAR(int, 0x00A326A4)     /* queried from g_pDisplayInfo, meaning unknown */
#define g_displayValue1         GAME_VAR(int, 0x00A326A0)
#define g_displayValue2         GAME_VAR(int, 0x00A326A8)
#define g_hMainWnd              GAME_VAR(HWND, 0x00A326AC)
#define g_fileVersionMS         GAME_VAR(DWORD, 0x00A326B0)
#define g_fileVersionLS         GAME_VAR(DWORD, 0x00A326B4)
#define g_hInstanceMutex        GAME_VAR(HANDLE, 0x00A326B8)

#define g_pGfxEngine            GAME_VAR(void *, 0x00A32A08)  /* IGfxEngine* */
#define g_pGuiEngine            GAME_VAR(void *, 0x00A32A0C)  /* IGuiEngine* */
#define g_pEventEngine          GAME_VAR(void *, 0x00A32A10)  /* CS4EventEngine* (derived from IEventEngine) */
#define g_pSoundEngine          GAME_VAR(void *, 0x00A32A14)  /* ISoundEngine* */
#define g_pObj_A32A1C           GAME_VAR(void *, 0x00A32A1C)
#define g_pObj_A32A20           GAME_VAR(void *, 0x00A32A20)
#define g_pConfig               GAME_VAR(void *, 0x00A32A34)  /* configuration database */
#define g_pObj_A32A38           GAME_VAR(void *, 0x00A32A38)
#define g_pTextManager          GAME_VAR(void *, 0x00A32A3C)  /* language text table */
#define g_libraryManager        ((void *)0x00A32D10)

/* System information filled in by CheckSystem (struct of 0x17 dwords at 0x7B8AD8) */
#define g_sysInfo               ((void *)0x007B8AD8)
#define g_sysInfo_osType        GAME_VAR(int, 0x007B8AD8)     /* 10 = Windows NT 4.0 */
#define g_sysInfo_hasMMX        GAME_VAR(char, 0x007B8AFC)
#define g_hasWinsock2           GAME_VAR(char, 0x007B8B30)

/* Add-on ("extra CD") objects created by CGameStateHandler::Init, see addons.c */
typedef struct ExtraCD {
    void **vtable;  /* CMissionCD 0x5DC270, CAddOn 0x5DC28C, CMissionCD2 0x5DC2A8, CMissionCD3 0x5DC2C4 */
    void  *guiSet;  /* GUI set with the add-on's start screens, loaded on first use */
    char   checked; /* IsAvailable() result is cached */
    char   available;
} ExtraCD;
#define g_pMissionCD            GAME_VAR(ExtraCD *, 0x007B8B4C) /* Extra1: Mission CD */
#define g_pAddOn                GAME_VAR(ExtraCD *, 0x007B8B50) /* Extra2: Add-On (Trojans) */
#define g_pMissionCD2           GAME_VAR(ExtraCD *, 0x007B8B54) /* Extra3: Mission CD 2 */
#define g_pMissionCD3           GAME_VAR(ExtraCD *, 0x007B8B58) /* Extra4: Mission CD 3 */
/* virtual ExtraCD::IsAvailable() (vtable slot 2), what the game calls everywhere */
#define ExtraCD_IsAvailable(cd) ((bool (CC_THISCALL *)(ExtraCD *))VFUNC(cd, 2))(cd)

/* Settings (filled from Config + command line by FUN_004e8490) */
#define g_cfg_7B8B80            GAME_VAR(int, 0x007B8B80)
#define g_cfgWindowHeight       GAME_VAR(int, 0x007B8CB0)
#define g_cfg_7B8D28            GAME_VAR(int, 0x007B8D28)
#define g_cfgLanguage           GAME_VAR(int, 0x007B8D48)     /* 1 = German */
#define g_cfgFullscreen         GAME_VAR(int, 0x007B8D98)     /* "gfxfullscreen" */
#define g_cfg_7B8DB8            GAME_VAR(int, 0x007B8DB8)
#define g_cfgWindowWidth        GAME_VAR(int, 0x007B8DC8)
#define g_cfgPlayIntro          GAME_VAR(int, 0x007B8E28)     /* pushes the intro-video states when 1 */
#define g_cfg_7B8E68            GAME_VAR(int, 0x007B8E68)

/* Objects reached through global pointers */
#define g_pStartupCheck         GAME_VAR(void *, 0x0065380C)  /* -> object at 0x7B89B0, vfunc1(1) must succeed */
#define g_pDisplayInfo          GAME_VAR(void *, 0x00653B1C)  /* -> object at 0x7B89EC */

/* Game state machine (CGameStateHandler) */
typedef struct GameState { void *stateFunc; int param; } GameState;
typedef struct StateNode { struct StateNode *next, *prev; GameState value; } StateNode;
#define g_stateList             ((void *)0x007B93C8)          /* std::list<GameState> */
#define g_stateListHead         GAME_VAR(StateNode *, 0x007B93CC)
#define g_pCurrentState         GAME_VAR(void *, 0x007B93D4)
#define g_stateListChanged      GAME_VAR(char, 0x007B93DC)
#define g_hStateModule          GAME_VAR(HMODULE, 0x007B93E0)
#define g_stateModuleAux        GAME_VAR(int, 0x007B93E8)
#define g_pDirectStartGame      GAME_VAR(void *, 0x007B65C0)
#define g_netValue_7B65F0       GAME_VAR(int, 0x007B65F0)
#define g_netTable_7B6618       ((int *)0x007B6618)           /* int[1000] */
#define g_pObj_7B875C           GAME_VAR(void *, 0x007B875C)  /* GUI set "Menu\\GUISetStartscreens.dat" */
#define g_pStartScreensGuiSet   g_pObj_7B875C
#define g_pRegistry             GAME_VAR(void *, 0x0065D728)  /* -> object at 0x7D20A0, vfunc 0 = KeyExists */

/* Main screen menu table built by S4R_BuildMainScreen: [button row][add-on combination] */
typedef struct MenuEntry { int command; int textId; uint8_t visible; uint8_t pad[3]; } MenuEntry;
#define g_mainMenu              ((MenuEntry (*)[16])0x00A158A8) /* [12][16] */
#define g_mainMenuCombo         GAME_VAR(int, 0x00A161A8)     /* 1 MD1 | 2 AddOn | 4 MD2 | 8 MD3 */
#define g_gameSettings          GAME_VAR(char *, 0x007B65C0)  /* same object as g_pDirectStartGame */

/* main menu state and its dialogs */
typedef struct EvnEvent {           /* CEvn_Event */
    void    *vtable;                /* CEvn_Event::`vftable' */
    unsigned type;                  /* message / menu command */
    unsigned wParam;
    unsigned lParam;
    unsigned extra;
    uint8_t  handled;
} EvnEvent;
typedef struct MainMenuState {      /* 0x10 bytes, vtable 0x5D9904 */
    const void *vtable;
    int         param;              /* +4: sub-menu to open right away (0 = main screen) */
    uint8_t     leave;              /* +8: Run() returns false when set */
    uint8_t     pad[3];
    int         keySequence;        /* +0xc: progress of the installation-check key combination */
} MainMenuState;
#define VTBL_MainMenuState      ((const void *)0x005D9904)
#define VTBL_GameState          ((const void *)0x005D816C)
#define g_pMusic                GAME_VAR(void *, 0x00A32A20)
#define g_pNetGame              g_pObj_A32A38
#define g_pFileFinder           g_pStartupCheck              /* vfunc 2: find a file matching a pattern */
#define g_pObj_65D6D0           GAME_VAR(void *, 0x0065D6D0)
#define g_cfgMusicOn            GAME_VAR(int, 0x007B8CC8)
#define g_cfgMusicVolume        GAME_VAR(int, 0x007B8E48)
#define g_cfgSound2On           GAME_VAR(int, 0x007B8C50)
#define g_cfgSound2Volume       GAME_VAR(int, 0x007B8CD8)
#define g_networkErrorText      ((MsvcString *)0x00A15890)   /* std::string shown by the error dialog */
#define g_currentDialog         GAME_VAR(int, 0x007B774C)
#define g_setupFlags            GAME_VAR(uint8_t, 0x00A15880) /* bit 0: add-on content available */
#define g_lobbyScroll           GAME_VAR(int, 0x00A0A538)
#define g_lobbySessionCount     GAME_VAR(int, 0x007B75DC)
#define g_lobbySessions         GAME_VAR(char **, 0x007B75E4)
#define g_lobbyRows             ((const int (*)[5])0x005FD62C)  /* [8][5] control ids per session row */
#define g_menuRenderInit        GAME_VAR(uint8_t, 0x007B8754)  /* function-static guard of Run() */
#define g_menuLastRender        GAME_VAR(DWORD, 0x007B8758)

/* main loop state */
#define g_stateCount            GAME_VAR(int, 0x007B93D0)
#define g_lastMouseTick         GAME_VAR(DWORD, 0x007B93D8)
#define g_quitRequested         GAME_VAR(char, 0x007B93DD)
#define g_screenshotRequested   GAME_VAR(char, 0x007B93E4)
#define g_pSystemEventHandler   GAME_VAR(void *, 0x007B8EC8)  /* IEvn_Handle* */

/* State functions pushed onto the state list */
#define STATE_MAIN_MENU         ((void *)0x004D4A40)
#define STATE_STARTUP           ((void *)0x004DC8E0)
#define STATE_VIDEO             ((void *)0x004DDE70)          /* param = video index */
#define STATE_DIRECT_GAME       ((void *)0x004C4850)

/* vtable of CS4EventEngine (the game's subclass of IEventEngine) */
#define VTBL_CS4EventEngine     ((void *)0x00604958)

/* ===================================================================== */
/* Original functions that are still called (not rebuilt)                 */
/* ===================================================================== */
#define FUN_00582300_ShowVersionTxt         ((void (CC_CDECL *)(void))0x00582300)   /* uses C++ try/catch */
#define FUN_005824d0_ShowFatalError         ((void (CC_CDECL *)(const char *))0x005824D0)
#define FUN_004e8490_ReadSettings           ((void (CC_CDECL *)(void))0x004E8490)  /* 2.9 KB of std::string code */
#define FUN_004eab90_GameLoopTick           ((bool (CC_CDECL *)(void))0x004EAB90)
#define FUN_004e2d70_CheckOS                ((bool (CC_CDECL *)(void))0x004E2D70)
#define FUN_004e2f80_CheckCPU               ((bool (CC_CDECL *)(void))0x004E2F80)
#define FUN_004e3080_CheckMemory            ((bool (CC_CDECL *)(void))0x004E3080)
#define FUN_004e2b90_TraceSystemInfo        ((void (CC_CDECL *)(void))0x004E2B90)
#define FUN_004e2b60_IsSupportedOS          ((bool (CC_CDECL *)(void))0x004E2B60)
#define FUN_0057e5d0_HasWinsock2            ((bool (CC_CDECL *)(void))0x0057E5D0)
#define FUN_004e30d0                        ((void (CC_CDECL *)(void))0x004E30D0)
#define FUN_005994e0_GetConfig              ((void *(CC_CDECL *)(void))0x005994E0)
#define FUN_004ebf70_RegisterMoreConfig     ((void (CC_CDECL *)(void))0x004EBF70)
#define FUN_0059cf60_LoadLibrary            ((void (CC_THISCALL *)(void *, const char *, int))0x0059CF60)
#define FUN_004f4ed0_CTextManager_ctor      ((void *(CC_THISCALL *)(void *, int))0x004F4ED0)
#define FUN_004bf870                        ((void (CC_CDECL *)(void))0x004BF870)
/* shutdown */
#define FUN_00583c30_dtor                   ((void (CC_THISCALL *)(void *))0x00583C30)
#define FUN_004f3410_dtor                   ((void (CC_THISCALL *)(void *))0x004F3410)
#define FUN_0059b3d0                        ((void *(CC_CDECL *)(void))0x0059B3D0)
#define FUN_0059b4c0                        ((void (CC_THISCALL *)(void *))0x0059B4C0)
#define FUN_004cb520                        ((void (CC_CDECL *)(void))0x004CB520)
#define FUN_0057e9a0                        ((void (CC_CDECL *)(void))0x0057E9A0)
/* CGameStateHandler::Init */
#define FUN_004ed850_StateList_Erase        ((StateNode **(CC_THISCALL *)(void *, StateNode **, StateNode *, StateNode *))0x004ED850)
#define FUN_004be800_StateList_Insert       ((StateNode **(CC_THISCALL *)(void *, StateNode **, StateNode *, const GameState *))0x004BE800)
#define FUN_004ec0d0                        ((void (CC_CDECL *)(void))0x004EC0D0)
#define FUN_004e3f60_FileExists            ((bool (CC_CDECL *)(const char *))0x004E3F60)          /* via the game's file system */
#define FUN_004e4180_ExtraCD_LoadGuiSet     ((void (CC_THISCALL *)(ExtraCD *, const char *))0x004E4180)
#define FUN_00572480_GetScreenManager       ((void *(CC_CDECL *)(void))0x00572480)
#define FUN_005726b0_ScreenManager_Current  ((int (CC_THISCALL *)(void *))0x005726B0)
#define FUN_00572550_ScreenManager_Show     ((void (CC_THISCALL *)(void *, int, void *, int, int))0x00572550)
#define FUN_00404ea0_Archive_Read           ((bool (CC_THISCALL *)(void *, int, int, void *, int))0x00404EA0)
#define FUN_004e0660_SaveScreenshot         ((void (CC_CDECL *)(void))0x004E0660)
#define MainScreenDialogProc                ((void *)0x00540420)    /* bool cb(int event, int ctrl, int param) */
#define FUN_004ec130_InitGfxEngine          ((bool (CC_CDECL *)(void))0x004EC130)
#define FUN_004e9060                        ((void (CC_CDECL *)(void))0x004E9060)
#define FUN_004ec7b0_InitSoundEngine        ((bool (CC_CDECL *)(void))0x004EC7B0)
#define FUN_004ec900_InitGfxManager         ((bool (CC_CDECL *)(void))0x004EC900)
#define FUN_004eca70_InitRTCompiler         ((bool (CC_CDECL *)(void))0x004ECA70)
#define FUN_004ecb50_InitSoundManager       ((bool (CC_CDECL *)(void))0x004ECB50)
#define FUN_004e9f00_SystemHandler_ctor     ((void *(CC_THISCALL *)(void *))0x004E9F00)
#define FUN_004ed920_ctor                   ((void *(CC_THISCALL *)(void *))0x004ED920)
#define FUN_004eb620                        ((bool (CC_CDECL *)(void))0x004EB620)
#define FUN_0057c6b0_ctor                   ((void *(CC_THISCALL *)(void *, int))0x0057C6B0)
#define FUN_0057c730                        ((void (CC_THISCALL *)(void *, int, int, int, int))0x0057C730)

/* configuration (config.c) */
typedef struct ConfigVar {          /* CConfigVar<int>, 0xC bytes; static globals constructed before WinMain */
    const void *vptr;               /* 0x5C6E78 (int variable), 0x604F5C base, 0x5C5A40 after destruction */
    uint8_t     valid;              /* +4: set to 1 by the base constructor */
    uint8_t     flag5, flag6;       /* +5, +6: constructor arguments, both 1 for every variable of the game */
    uint8_t     flag7;              /* +7: 0 */
    int         value;              /* +8: what the game reads, e.g. g_cfgPlayIntro is ShowVideos.value */
} ConfigVar;
#define VTBL_ConfigVarInt       ((const void *)0x005C6E78)
#define VTBL_ConfigVarBase      ((const void *)0x00604F5C)
#define VTBL_ConfigVarDestroyed ((const void *)0x005C5A40)
#define VTBL_ConfigManagerBase  ((const void *)0x00604EAC)
#define VTBL_ConfigManager      ((const void *)0x00604EF0)
#define g_pConfigManager        GAME_VAR(void *, 0x00A32B6C)   /* singleton behind FUN_005994e0 / g_pConfig */
#define g_configMapNil          GAME_VAR(void *, 0x00779884)   /* shared nil node of std::map<...> (VC6 _Tree) */
#define g_configMapNilRefs      GAME_VAR(int, 0x00779880)
#define g_playerNameW           ((MsvcWString *)0x007B8D00)
#define g_aiNamesW              ((MsvcWString *)0x007B8BA8)    /* [9]: "(AI) " + AINAMES.Player1..9 */
#define g_aiNamesWEnd           ((MsvcWString *)0x007B8C38)
#define g_helpUrlEnglish        ((MsvcString *)0x007B8C38)
#define g_normUrlEnglish        ((MsvcString *)0x007B8B88)
#define g_helpUrlGerman         ((MsvcString *)0x007B8C98)
#define g_normUrlGerman         ((MsvcString *)0x007B8CF0)
#define g_manualUrl             ((MsvcString *)0x007B8E10)
#define g_tipsUrl               ((MsvcString *)0x007B8E50)
#define g_cfgGfxMode            GAME_VAR(int, 0x007B8D88)
#define g_cfgBorderScroll       GAME_VAR(int, 0x007B8E38)
#define g_cfgScrollStep         GAME_VAR(int, 0x007B8D78)
#define game_atexit             ((int (CC_CDECL *)(void (CC_CDECL *)(void)))0x005B0204)
#define game_operator_plus      ((MsvcString * (CC_CDECL *)(MsvcString *, const char *, const MsvcString *))0x005B013C)
#define crt_mbstowcs            ((size_t (CC_CDECL *)(wchar_t *, const char *, size_t))IAT_PTR(0x005C1730))
#define crt_wcslen              ((size_t (CC_CDECL *)(const wchar_t *))IAT_PTR(0x005C1794))
/* config manager virtual functions besides the ones below */
#define Config_GetEntry(cfg, sec, key) ((void *(CC_THISCALL *)(void *, const char *, const char *))VFUNC(cfg, 6))(cfg, sec, key)
#define Config_Save(cfg, sec, path)    ((void (CC_THISCALL *)(void *, const char *, const char *))VFUNC(cfg, 9))(cfg, sec, path)
#define Config_Register(cfg, sec, key, var) \
    ((void (CC_THISCALL *)(void *, const char *, const char *, void *))VFUNC(cfg, 12))(cfg, sec, key, var)
#define Config_LoadFile(cfg, path, sec) ((bool (CC_THISCALL *)(void *, const char *, const char *))VFUNC(cfg, 16))(cfg, path, sec)
#define ConfigEntry_SetString(e, s)    ((void (CC_THISCALL *)(void *, const MsvcString *))VFUNC(e, 5))(e, s)

/* main menu state (menustate.c) */
#define FUN_004bf960_StateList_PushBack     ((void (CC_THISCALL *)(void *, const GameState *))0x004BF960)
#define FUN_004c0230_GameState_Copy         ((void (CC_CDECL *)(GameState *, const GameState *))0x004C0230)
#define FUN_004ecc90_SetGuiGfxMode          ((void (CC_CDECL *)(int))0x004ECC90)
#define FUN_004f37d0_Music_SetVolume        ((void (CC_THISCALL *)(void *, int))0x004F37D0)
#define FUN_004f3840_Music_SetVolume2       ((void (CC_THISCALL *)(void *, int))0x004F3840)
#define FUN_004f43d0_Music_Play             ((void (CC_THISCALL *)(void *, int, int, const char *))0x004F43D0) /* -> StartPlaylist */
#define FUN_004f4450_Music_Stop             ((void (CC_THISCALL *)(void *))0x004F4450)
#define FUN_0057c730_NetGame_Start          ((bool (CC_THISCALL *)(void *, int, int, int, const char *))0x0057C730)
#define FUN_0057d390                        ((void (CC_CDECL *)(int, int))0x0057D390)
#define FUN_005723d0_GuiSound               ((void (CC_CDECL *)(int))0x005723D0)
#define FUN_004d56c0_GetManualPath          ((MsvcString * (CC_CDECL *)(MsvcString *))0x004D56C0)  /* returns std::string */
#define FUN_004d5800_GetTipsPath            ((MsvcString * (CC_CDECL *)(MsvcString *))0x004D5800)
#define FUN_004ed430_ShowHtml               ((bool (CC_CDECL *)(MsvcString, MsvcString))0x004ED430) /* strings by value, destroyed by the callee */
#define MainScreenErrorDialogProc           ((void *)0x0053EF70)

/* BaseLib IFile / CFileEx (classes from ..\BaseLib\Include\File.h and FileEx.h, inlined by the compiler).
 * Their member functions are called on objects the rebuilt code lays out exactly like VC6 did. */
typedef struct GameFile {          /* IFile, 0x30 bytes */
    const void *vptr;              /* +0x00 */
    MsvcString  name;              /* +0x04 */
    int         field14;           /* +0x14 */
    MsvcString  delimiters;        /* +0x18 */
    int         field28;           /* +0x28 */
    int         field2c;           /* +0x2c */
} GameFile;
typedef struct GameFileEx {        /* CFileEx : IFile, virtual IFileEx, 0x54 bytes */
    GameFile    file;              /* +0x00 */
    const int  *vbptr;             /* +0x30 */
    int         field34;           /* +0x34 */
    uint8_t     flag38, flag39;    /* +0x38 */
    uint8_t     pad3a[2];
    int         field3c;           /* +0x3c */
    int         field40, field44, field48;
    int         vtordisp;          /* +0x4c */
    const void *vbaseVptr;         /* +0x50: the virtual base IFileEx */
} GameFileEx;
#define VTBL_IFile_base     ((const void *)0x005C1B48)
#define VTBL_IFile          ((const void *)0x005C1B68)
#define VTBL_CFileEx        ((const void *)0x005C1C94)
#define VTBL_CFileEx_IFileEx ((const void *)0x005C1C68)
#define VTBL_IFileEx        ((const void *)0x005C1CB4)
#define VBTBL_CFileEx       ((const int *)0x005C1CDC)
#define FILE_H              "..\\BaseLib\\Include\\File.h"
#define FILEEX_H            "..\\BaseLib\\Include\\FileEx.h"
#define FUN_00588ef0_File_Open      ((void (CC_THISCALL *)(GameFile *, const MsvcString *, int, const char *, int))0x00588EF0)
#define FUN_00589090_File_GetSize   ((unsigned (CC_THISCALL *)(GameFile *))0x00589090)
#define FUN_00589000_File_Read      ((void (CC_THISCALL *)(GameFile *, void *, unsigned, int, const char *, int))0x00589000)
#define FUN_005890e0_File_Close     ((void (CC_THISCALL *)(GameFile *, const char *, int))0x005890E0)
#define FUN_00589f90_FileEx_Open    ((void (CC_THISCALL *)(void *, const char *, int, int, const char *, int))0x00589F90)
#define FUN_0058a2b0_FileEx_GetSize ((unsigned (CC_THISCALL *)(GameFileEx *))0x0058A2B0)
#define FUN_0058a0e0_FileEx_Read    ((void (CC_THISCALL *)(void *, void *, int, unsigned, const char *, int))0x0058A0E0)
#define FUN_0058a2d0_FileEx_Close   ((void (CC_THISCALL *)(void *, const char *, int))0x0058A2D0)

/* Config database virtual functions (object returned by FUN_005994e0) */
#define Config_SetCommandLine(cfg, sec, argc, argv) \
    ((void (CC_THISCALL *)(void *, const char *, unsigned, char **))VFUNC(cfg, 2))(cfg, sec, argc, argv)
#define Config_GetInt(cfg, sec, key, def) \
    ((int (CC_THISCALL *)(void *, const char *, const char *, int))VFUNC(cfg, 3))(cfg, sec, key, def)
#define Config_GetString(cfg, ret, sec, key, def) \
    ((MsvcString * (CC_THISCALL *)(void *, MsvcString *, const char *, const char *, const MsvcString *))VFUNC(cfg, 5))(cfg, ret, sec, key, def)
#define Config_RegisterTable(cfg, table, count) \
    ((void (CC_THISCALL *)(void *, const void *, int))VFUNC(cfg, 7))(cfg, table, count)

/* "scalar deleting destructor" virtual call: obj->~T(); operator delete(obj) */
#define CppDeleteObject(obj, slot) ((void (CC_THISCALL *)(void *, int))VFUNC(obj, slot))(obj, 1)

/* ===================================================================== */
/* Rebuilt functions (C source in this project)                           */
/* ===================================================================== */
int   CC_STDCALL  S4R_WinMain(HINSTANCE hInstance, HINSTANCE hPrev, LPSTR cmdLine, int nShow); /* 0x582800 */
void  CC_CDECL    S4R_Trace(const char *fmt, ...);                                            /* 0x4f69b0 */
bool  CC_FASTCALL S4R_GetFileVersion(const char *path, DWORD *pMS, DWORD *pLS);              /* 0x583710 */
bool  CC_CDECL    S4R_IsDirectory(const char *path);                                          /* 0x5836e0 */
void  CC_CDECL    S4R_FixupWorkingDirectory(void);                                            /* 0x583500 */
void  CC_CDECL    S4R_FormatModuleBuildDate(char *buf, int size, HMODULE module);             /* 0x583650 */
void  CC_CDECL    S4R_ReadSerialNumber(void);                                                 /* 0x583480 */
bool  CC_CDECL    S4R_ParseCommandLine(bool keepProgramName);                                 /* 0x583280 */
int   CC_CDECL    S4R_CountCommandLineArgs(const char *cmdLine);                              /* 0x5833c0 */
void  CC_CDECL    S4R_FreeCommandLine(void);                                                  /* 0x583440 */
bool  CC_CDECL    S4R_CheckSystem(bool traceInfo);                                            /* 0x4e2a70 */
void  CC_CDECL    S4R_ClearReadOnly(const char *dir, const char *pattern);                    /* 0x583090 */
void  CC_CDECL    S4R_ClearReadOnlyGfxFiles(void);                                            /* 0x583060 */
void  CC_CDECL    S4R_CreateEventEngine(void);                                                /* 0x583170 */
int   CC_CDECL    S4R_GetSystemLanguage(void);                                                /* 0x5825a0 */
bool  CC_CDECL    S4R_RegisterLibraries(void);                                                /* 0x4ec100 */
void *CC_CDECL    S4R_CreateTextManager(int language);                                        /* 0x4f5650 */
ATOM  CC_CDECL    S4R_RegisterWindowClass(HINSTANCE hInstance);                               /* 0x581c00 */
bool  CC_CDECL    S4R_RegisterConfigTables(void);                                             /* 0x4ebd70 */
void  CC_CDECL    S4R_ApplyConfigOverrides(void);                                             /* 0x4e8ff0 */
bool  CC_CDECL    S4R_GameStateHandlerInit(void);                                             /* 0x4eadf0 */
void  CC_CDECL    S4R_Shutdown(void);                                                         /* 0x4eb4c0 */
void  CC_CDECL    S4R_Cleanup(void);                                                          /* 0x583250 */
bool  CC_CDECL    S4R_GameLoopTick(void);                                                     /* 0x4eab90 */

/* addons.c */
ExtraCD *CC_CDECL S4R_NewMissionCD(void);                                                     /* 0x4e3c70 */
ExtraCD *CC_CDECL S4R_NewAddOn(void);                                                         /* 0x4e3cf0 */
ExtraCD *CC_CDECL S4R_NewMissionCD2(void);                                                    /* 0x4e3d70 */
ExtraCD *CC_CDECL S4R_NewMissionCD3(void);                                                    /* 0x4e3df0 */
bool  CC_THISCALL S4R_ExtraCD_IsAvailable(ExtraCD *self);                                     /* 0x4e43d0 */
void  CC_THISCALL S4R_ExtraCD_ShowMainScreen(ExtraCD *self, int a, int b);                    /* 0x4e43f0 */
bool  CC_CDECL    S4R_AllFilesExist(const char *const *files);                                /* 0x4e4150 */
bool  CC_THISCALL S4R_MissionCD_Detect(ExtraCD *self);                                        /* 0x4e4430 */
bool  CC_THISCALL S4R_AddOn_Detect(ExtraCD *self);                                            /* 0x4e44d0 */
bool  CC_THISCALL S4R_MissionCD2_Detect(ExtraCD *self);                                       /* 0x4e4550 */
bool  CC_THISCALL S4R_MissionCD3_Detect(ExtraCD *self);                                       /* 0x4e45f0 */
void  CC_THISCALL S4R_MissionCD_ShowStartScreen(ExtraCD *self, int a, int b);                 /* 0x4e4480 */
void  CC_THISCALL S4R_AddOn_ShowStartScreen(ExtraCD *self, int a, int b);                     /* 0x4e4520 */
void  CC_THISCALL S4R_MissionCD2_ShowStartScreen(ExtraCD *self, int a, int b);                /* 0x4e45a0 */
void  CC_THISCALL S4R_MissionCD3_ShowStartScreen(ExtraCD *self, int a, int b);                /* 0x4e4640 */
bool  CC_THISCALL S4R_Registry_KeyExists(void *self, const char *key);                        /* 0x4f3020 */
bool  CC_CDECL    S4R_MapAddOnsAvailable(void *archive, void *header);                        /* 0x4e65f0 */
void  CC_THISCALL S4R_RandomizeRaces(void *self);                                             /* 0x4ce490 */

/* mainmenu.c */
void  CC_CDECL    S4R_BuildMainScreen(void);                                                  /* 0x53f1d0 */
bool  CC_CDECL    S4R_CreateGuiEngine(void *guiSet);                                          /* 0x4d6050 */

/* config.c */
void *CC_CDECL    S4R_GetConfig(void);                                                        /* 0x5994e0 */
ConfigVar *CC_THISCALL S4R_ConfigVarBase_ctor(ConfigVar *self, const char *section, const char *key, int a, int b); /* 0x599320 */
ConfigVar *CC_THISCALL S4R_ConfigVar_ctor(ConfigVar *self, const char *section, const char *key, int def); /* 0x4498c0 */
ConfigVar *CC_THISCALL S4R_ConfigVar_DeletingDtor(ConfigVar *self, int flags);               /* 0x4498f0 */
void  CC_THISCALL S4R_ConfigVar_dtor(ConfigVar *self);                                        /* 0x449910 */
void  CC_CDECL    S4R_LoadConfigFile(const char *name, const char *section);                  /* 0x4ebec0 */
void  CC_CDECL    S4R_LoadConfigFiles(void);                                                  /* 0x4ebf70 */
bool  CC_CDECL    S4R_CreateTextManagerFromConfig(void);                                      /* 0x4ec0d0 */
void  CC_CDECL    S4R_SaveGameSettings(void);                                                 /* 0x4bf870 */
void  CC_CDECL    S4R_ReadSettings(void);                                                     /* 0x4e8490 */
void  CC_CDECL    S4R_SetPlayerName(MsvcWString name);                                        /* 0x4e90a0 */
void  CC_CDECL    S4R_LoadAINames(void);                                                      /* 0x4e9220 */
#define CONFIG_VAR(n, thunk, bytes, var, section, key, def, guard, bit) void CC_CDECL S4R_ConfigVarInit_##n(void);
#include "configvars.inc"
#undef CONFIG_VAR

/* menustate.c */
MainMenuState *CC_CDECL S4R_MainMenuState_Create(int param);                                 /* 0x4d4a40 */
MainMenuState *CC_THISCALL S4R_MainMenuState_ctor(MainMenuState *self, int param);           /* 0x4d4aa0 */
MainMenuState *CC_THISCALL S4R_MainMenuState_DeletingDtor(MainMenuState *self, int flags);   /* 0x4d5130 */
void  CC_THISCALL S4R_MainMenuState_dtor(MainMenuState *self);                                /* 0x4d5150 */
bool  CC_THISCALL S4R_MainMenuState_HandleEvent(MainMenuState *self, const EvnEvent *ev);     /* 0x4d51a0 */
bool  CC_THISCALL S4R_MainMenuState_Run(MainMenuState *self);                                 /* 0x4d5940 */
void  CC_CDECL    S4R_OpenStartScreens(void);                                                 /* 0x4d59c0 */
bool  CC_CDECL    S4R_MainScreenDialogProc(int event, int ctrl, int param);                   /* 0x540420 */
void  CC_CDECL    S4R_InitGameSetupDialog(void);                                              /* 0x53d8f0 */
void  CC_CDECL    S4R_UpdateLobbyList(void);                                                  /* 0x532e70 */


/* diagnostics of the rebuild itself */
void S4R_Log(const char *fmt, ...);

#endif
