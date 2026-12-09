/*
 * s4.h - address map of S4_Main.exe (Settlers IV Gold, file timestamp 3F8BE5BB, 2003-10-14)
 *
 * Everything listed here still lives in the original executable: global
 * variables, imports, and the functions that have NOT been rebuilt (they keep
 * their Ghidra-style names, FUN_xxxxxxxx, where their purpose is unknown).
 * The rebuilt free functions are declared at the bottom.
 *
 * Every class has its own header, <folder>/<ClassName>.hpp, included below: interfaces
 * of the engine DLLs and of original classes, whose inline members call the original
 * code, and the rebuilt classes with the hook entry points of their members.
 *   engine/       interfaces of the engine DLLs (EventEngine, GfxEngine, GuiEngine2, SoundEngine)
 *   io/           BaseLib files and the game's file system
 *   config/       the configuration manager and configuration variables
 *   resources/    texts, graphics files and sounds of the game
 *   addons/       the add-ons ("extra CDs")
 *   game/         the game itself: logic, the settings of a game, the state machine
 *   game/states/  the game states (menu screens and the running game)
 * Headers include each other by their path from main\src (build.cmd passes -I main\src).
 *
 * Class names come from the game's RTTI (".?AVCStateLocalType@@" etc.) where it
 * has them; tools\rtti.py lists them with their vtables.
 */
#ifndef S4R_S4_H
#define S4R_S4_H

/* Namespaces of the classes. Every class is declared in one of them (in its header). They are declared
 * here, and brought into scope with using-directives, before any header is included: the headers name
 * their classes without the prefix too. */
namespace msvc6 {}              /* MSVC runtime and ABI mirrors (msvc6.h, MSVCRT structs) */
namespace io {}
namespace io::archive {}
namespace engine {}
namespace util {}
namespace config {}
namespace addons {}
namespace resources {}
namespace game {}
namespace game::net {}
namespace game::states {}
namespace game::script {}
namespace game::states::campaigns {}
namespace game::savegame {}
namespace game::animals {}
namespace game::movement {}
namespace game::roles {}
using namespace msvc6;
using namespace io;
using namespace io::archive;
using namespace engine;
namespace engine { void S4R_GfxInstallSurfacePatch(); }
using namespace util;
using namespace config;
using namespace addons;
using namespace resources;
using namespace game;
using namespace game::net;
using namespace game::states;
using namespace game::script;
using namespace game::states::campaigns;
using namespace game::savegame;
using namespace game::animals;
using namespace game::movement;
using namespace game::roles;

#include "msvc6.h"


#define S4_MAIN_TIMESTAMP 0x3F8BE5BBu

/* ===================================================================== */
/* Imports of S4_Main.exe (IAT slots)                                     */
/* ===================================================================== */

/* MSVCRT.DLL - called through the game's IAT so the game's CRT state is used */
namespace msvc6 {
struct MsvcTm { int sec, min, hour, mday, mon, year, wday, yday, isdst; };
}
#define crt_sprintf    ((int (CC_CDECL *)(char *, const char *, ...))IAT_PTR(0x005C1780))
#define crt_snprintf   ((int (CC_CDECL *)(char *, size_t, const char *, ...))IAT_PTR(0x005C1770))
#define crt_vsnprintf  ((int (CC_CDECL *)(char *, size_t, const char *, va_list))IAT_PTR(0x005C1774))
#define crt_splitpath  ((void (CC_CDECL *)(const char *, char *, char *, char *, char *))IAT_PTR(0x005C1748))
#define crt_controlfp  ((unsigned (CC_CDECL *)(unsigned, unsigned))IAT_PTR(0x005C1758))
#define crt_srand      ((void (CC_CDECL *)(unsigned))IAT_PTR(0x005C16E0))
#define crt_rand       ((int (CC_CDECL *)(void))IAT_PTR(0x005C1784))
#define crt_getcwd     ((char *(CC_CDECL *)(char *, int))IAT_PTR(0x005C16D8))
#define crt_chdir      ((int (CC_CDECL *)(const char *))IAT_PTR(0x005C16DC))
#define crt_stricmp    ((int (CC_CDECL *)(const char *, const char *))IAT_PTR(0x005C161C))
#define crt_gmtime     ((MsvcTm * (CC_CDECL *)(const int32_t *))IAT_PTR(0x005C16D4))
#define crt_malloc     ((void *(CC_CDECL *)(size_t))IAT_PTR(0x005C16CC))
#define crt_free       ((void (CC_CDECL *)(void *))IAT_PTR(0x005C16D0))
#define crt_strstr     ((char *(CC_CDECL *)(const char *, const char *))IAT_PTR(0x005C169C))
#define crt_exit       ((void (CC_CDECL *)(int))IAT_PTR(0x005C1768))
#define crt_wcstombs   ((size_t (CC_CDECL *)(char *, const wchar_t *, size_t))IAT_PTR(0x005C1728))
#define crt_mbstowcs   ((size_t (CC_CDECL *)(wchar_t *, const char *, size_t))IAT_PTR(0x005C1730))
#define crt_wcslen     ((size_t (CC_CDECL *)(const wchar_t *))IAT_PTR(0x005C1794))
#define crt_time       ((int32_t (CC_CDECL *)(int32_t *))IAT_PTR(0x005C1750))
#define crt_localtime  ((MsvcTm * (CC_CDECL *)(const int32_t *))IAT_PTR(0x005C1754))
#define crt_wcscpy     ((wchar_t *(CC_CDECL *)(wchar_t *, const wchar_t *))IAT_PTR(0x005C1698))
/* operator new / operator delete / atexit of the game (thunks into MSVCRT); runtime.cpp routes C++ new/delete here */
#define game_new       ((void *(CC_CDECL *)(size_t))0x005B0242)
#define game_delete    ((void (CC_CDECL *)(void *))0x005AFEF6)
#define game_atexit    ((int (CC_CDECL *)(void (CC_CDECL *)(void)))0x005B0204)
#define game_purecall  ((int (CC_CDECL *)(void))0x005B037A)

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

/* ===================================================================== */
/* Classes                                                                */
/* ===================================================================== */
#include "engine/IEventEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/IVideoEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/ISoundEngine.hpp"

#include "io/CFile.hpp"
#include "io/CFileEx.hpp"
#include "io/CFileSystem.hpp"
#include "io/CMapFile.hpp"

#include "config/CConfigManager.hpp"
#include "config/CConfigVar.hpp"

#include "resources/CTextManager.hpp"
#include "resources/CGfxManager.hpp"
#include "resources/CSoundManager.hpp"

#include "addons/IExtraCD.hpp"
#include "addons/CExtraCD.hpp"
#include "addons/CMissionCD.hpp"
#include "addons/CAddOn.hpp"
#include "addons/CMissionCD2.hpp"
#include "addons/CMissionCD3.hpp"
#include "addons/CRegistry.hpp"
#include "game/CMapHeader.hpp"

#include "game/CLogic.hpp"
#include "game/CMapObject.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/IScriptFile.hpp"
#include "game/script/CStdScriptFile.hpp"
#include "game/script/CScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/ScriptFileChecks.hpp"
#include "io/FileLookup.hpp"
#include "game/InstallationCheck.hpp"
#include "game/MapCells.hpp"
#include "game/ecosector/SectorTables.hpp"
#include "game/script/ScriptLoader.hpp"
#include "io/Cipher.hpp"
#include "io/archive/CLibraryArchive.hpp"
#include "io/stream/CMemStream.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/CSupplyKindMap.hpp"
#include "game/ecosector/CEcoSectorIterator.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/CHJBMgr.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/CNetGame.hpp"
#include "util/CTraceRing.hpp"
#include "game/CObjectLists.hpp"
#include "game/CObjectView.hpp"
#include "game/movement/CWalking.hpp"
#include "game/movement/CWalkingCells.hpp"
#include "game/movement/CWalkingNormal.hpp"
#include "game/movement/CWalkingWorker.hpp"
#include "game/movement/CWalkingCatapult.hpp"
#include "game/movement/CWalkingShip.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/CHunterRole.hpp"
#include "game/roles/CPioneerRole.hpp"
#include "game/roles/CHouseWorkerRole.hpp"
#include "game/roles/CCarrierRole.hpp"
#include "game/animals/CAnimalQuotas.hpp"
#include "game/animals/AnimalPool.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "game/animals/CAnimalKind.hpp"
#include "game/animals/AnimalSpots.hpp"
#include "util/DwordVector.hpp"
#include "util/StaticRegistry.hpp"
#include "game/ObjectIds.hpp"
#include "game/ObjectBase.hpp"
#include "game/CPersistence.hpp"
#include "game/ecosector/CBuildingSupplyPriority.hpp"
#include "game/Building.hpp"
#include "game/CDecoObject.hpp"
#include "game/MovingEntity.hpp"
#include "game/animals/CAnimal.hpp"
#include "game/animals/CLandAnimal.hpp"
#include "game/animals/AnimalCreate.hpp"
#include "game/CGameType.hpp"
#include "game/CScreenManager.hpp"
#include "game/CTextScroller.hpp"
#include "game/CStatistic.hpp"
#include "game/CEndStatistic.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/CGameSettings.hpp"
#include "game/savegame/CGameChunkGeneral.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/StateList.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/CStateGame.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "game/states/CStateLocalType.hpp"
#include "game/states/CStateCredits.hpp"
#include "game/states/CStateVictoryScreen.hpp"
#include "game/states/CStateMessageBox.hpp"
#include "game/states/CStateTutorial.hpp"
#include "game/states/campaigns/CStateCampaign3X3.hpp"
#include "game/states/CStateBriefing.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "game/states/CStateEcoStatistic.hpp"
#include "game/states/CStateVideo.hpp"
#include "game/states/CStateSlideshow.hpp"
#include "game/states/CStateAOSplash.hpp"
#include "game/states/campaigns/CStateAOCampaigns.hpp"
#include "game/states/campaigns/CStateCampaignDark.hpp"
#include "game/savegame/CStateLoadType.hpp"
#include "game/savegame/CStateLoadGame.hpp"

/* "scalar deleting destructor" virtual call of an object of the original code: obj->~T(); operator delete(obj) */
#define CppDeleteObject(obj, slot) ((void (CC_THISCALL *)(void *, int))VFUNC(obj, slot))(obj, 1)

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

#define g_pGfxEngine            GAME_VAR(IGfxEngine *, 0x00A32A08)
#define g_pGuiEngine            GAME_VAR(IGuiEngine *, 0x00A32A0C)
#define g_pEventEngine          GAME_VAR(IEventEngine *, 0x00A32A10) /* IEventEngine (EventEngine.dll) */
#define g_pSoundEngine          GAME_VAR(ISoundEngine *, 0x00A32A14)
#define g_pGfxManager           GAME_VAR(CGfxManager *, 0x00A32A1C) /* CGfxManager.cpp */
#define g_pMusic                GAME_VAR(CSoundManager *, 0x00A32A20) /* CSoundManager.cpp */
#define g_pConfig               GAME_VAR(CConfigManager *, 0x00A32A34)
#define g_pNetGame              GAME_VAR(void *, 0x00A32A38)  /* network / local game session object */
#define g_pTextManager          GAME_VAR(CTextManager *, 0x00A32A3C)
#define g_libraryManager        GAME_VAR(io::archive::CLibraryArchive *, 0x00A32D10) /* the game.lib / gfx.lib archive */
/* the Winsock library (WS2_32.DLL, or wsock32.DLL): loaded by HasWinsock2 (0x57E5D0, original), freed by S4R_UnloadWinsock */
#define g_hWinsock              GAME_VAR(HMODULE, 0x00A32598)

/* System information filled in by CheckSystem (struct of 0x17 dwords at 0x7B8AD8) */
#define g_sysInfo               ((void *)0x007B8AD8)
#define g_sysInfo_osType        GAME_VAR(int, 0x007B8AD8)     /* 10 = Windows NT 4.0 */
#define g_sysInfo_hasMMX        GAME_VAR(char, 0x007B8AFC)
#define g_hasWinsock2           GAME_VAR(char, 0x007B8B30)
#define g_possibleResolutions   GAME_VAR(int, 0x007B8E74)   /* resolution modes the GfxEngine accepts (1..3) */

/* Add-on objects created by CGameStateHandler::Init */
#define g_pMissionCD            GAME_VAR(IExtraCD *, 0x007B8B4C) /* Extra1: Mission CD */
#define g_pAddOn                GAME_VAR(IExtraCD *, 0x007B8B50) /* Extra2: Add-On (Trojans) */
#define g_pMissionCD2           GAME_VAR(IExtraCD *, 0x007B8B54) /* Extra3: Mission CD 2 */
#define g_pMissionCD3           GAME_VAR(IExtraCD *, 0x007B8B58) /* Extra4: Mission CD 3 */

/* Settings (configuration variables and ReadSettings, CConfigManager.cpp) */
#define g_cfgTextureQuality     GAME_VAR(int, 0x007B8B80)     /* GAMESETTINGS.TextureQuality */
#define g_cfgWindowHeight       GAME_VAR(int, 0x007B8CB0)
#define g_cfgLandscapeHw        GAME_VAR(int, 0x007B8D28)     /* GAMESETTINGS.LandscapeHardware */
#define g_cfgLanguage           GAME_VAR(int, 0x007B8D48)     /* 1 = German */
#define g_cfgFullscreen         GAME_VAR(int, 0x007B8D98)     /* "gfxfullscreen" */
#define g_cfgObjectHw           GAME_VAR(int, 0x007B8DB8)     /* GAMESETTINGS.ObjectHardware */
#define g_cfgPureSoftware       GAME_VAR(int, 0x007B8E08)     /* ADVGAMESETTINGS.PureSoftwareMode */
#define g_cfgForceBlit          GAME_VAR(int, 0x007B8D68)     /* ADVGAMESETTINGS.ForceBlit */
#define g_cfgWindowWidth        GAME_VAR(int, 0x007B8DC8)
#define g_cfgAILevel            GAME_VAR(int, 0x007B8DF8)     /* GAMESETTINGS.AILevel */
#define g_cfgPlayIntro          GAME_VAR(int, 0x007B8E28)     /* ADVGAMESETTINGS.ShowVideos */
#define g_cfgFiltering          GAME_VAR(int, 0x007B8E68)     /* GAMESETTINGS.Filtering */
#define g_cfgMusicOn            GAME_VAR(int, 0x007B8CC8)
#define g_cfgMusicVolume        GAME_VAR(int, 0x007B8E48)
#define g_cfgSound2On           GAME_VAR(int, 0x007B8C50)
#define g_cfgSound2Volume       GAME_VAR(int, 0x007B8CD8)
#define g_cfgGfxMode            GAME_VAR(int, 0x007B8D88)     /* GAMESETTINGS.Screenmode: resolution index */
#define g_cfgBorderScroll       GAME_VAR(int, 0x007B8E38)
#define g_cfgScrollStep         GAME_VAR(int, 0x007B8D78)

/* Objects reached through global pointers */
#define g_pFileSystem           GAME_VAR(CFileSystem *, 0x0065380C) /* -> object at 0x7B89B0 */
#define g_pDisplayInfo          GAME_VAR(void *, 0x00653B1C)  /* -> object at 0x7B89EC */
#define g_pRegistry             GAME_VAR(void *, 0x0065D728)  /* CRegistry, -> object at 0x7D20A0, vfunc 0 = KeyExists */
#define g_pObj_65D6D0           GAME_VAR(void *, 0x0065D6D0)

#define g_stateList             ((game::StateList *)0x007B93C8) /* std::list<GameState>, game/StateList.hpp */
#define g_stateListHead         GAME_VAR(StateNode *, 0x007B93CC)
#define g_stateCount            GAME_VAR(int, 0x007B93D0)
#define g_pCurrentState         GAME_VAR(CGameState *, 0x007B93D4)
#define g_lastMouseTick         GAME_VAR(DWORD, 0x007B93D8)
#define g_stateListChanged      GAME_VAR(char, 0x007B93DC)
#define g_quitRequested         GAME_VAR(char, 0x007B93DD)
#define g_hStateModule          GAME_VAR(HMODULE, 0x007B93E0)
#define g_screenshotRequested   GAME_VAR(char, 0x007B93E4)
#define g_stateModuleAux        GAME_VAR(int, 0x007B93E8)
#define g_pSystemEventHandler   GAME_VAR(void *, 0x007B8EC8)  /* CGameStateEventHandle (IEvn_Handle) */
/* the save list (CStateLoadGame.cpp); 0x7B65F0 is the lParam of the GUI commands 0x26B / 0x26C after saving */
#define g_saveListInfo          GAME_VAR(int, 0x007B65F0)     /* 5 after CGameStateHandler::Init, meaning unknown */
#define g_saveList              GAME_VAR(SaveEntry **, 0x007B65F4) /* = g_saveTable once a list was built */
#define g_saveCount             GAME_VAR(int, 0x007B65F8)
#define g_saveName              (*(MsvcString *)0x007B65FC)   /* the save chosen in the list (without ".exe") */
#define g_saveIsNetGame         GAME_VAR(uint8_t, 0x007B660C) /* the current game is a network game (kind 2) */
#define g_saveTable             ((SaveEntry **)0x007B6618)    /* SaveEntry *[1000] */
#define g_pStartScreensGuiSet   GAME_VAR(void *, 0x007B875C)  /* "Menu\\GUISetStartscreens.dat" */

/* The settings of the game to be started (CGameSettings? object of 0x4C4 bytes) */
#define g_gameSettings          GAME_VAR(char *, 0x007B65C0)
#define GS_INT(off)             (*(int *)(g_gameSettings + (off)))
#define g_pGameSettings         ((CGameSettings *)g_gameSettings) /* CGameSettings.cpp */

/* State factories of states that are still original (the state list stores these functions) */
#define STATE_MAIN_MENU         ((GameStateFactory)0x004D4A40) /* CStateMainMenu (rebuilt, the address is hooked) */
#define STATE_STARTUP           ((GameStateFactory)0x004DC8E0)
#define STATE_VIDEO             ((GameStateFactory)0x004DDE70) /* param = video index */
#define STATE_GAME              ((GameStateFactory)0x004C4850) /* CStateGame */
#define STATE_MESSAGE           ((GameStateFactory)0x004DC020) /* CStateMessageBox, param = text id */
#define STATE_MULTIPLAYER       ((GameStateFactory)0x004D3A10)
#define STATE_TUTORIAL          ((GameStateFactory)0x004DD060)
#define STATE_CREDITS           ((GameStateFactory)0x004C3270)
#define STATE_MENU_MISSIONCD    ((GameStateFactory)0x004D9DB0)
#define STATE_MENU_ADDON        ((GameStateFactory)0x004BF450)
#define STATE_MENU_MISSIONCD2   ((GameStateFactory)0x004D77F0)
#define STATE_MENU_MISSIONCD3   ((GameStateFactory)0x004DF860)
#define STATE_NETGAME_LOBBY     ((GameStateFactory)0x004D1120)
#define STATE_NETGAME           ((GameStateFactory)0x004CD040)
#define STATE_CAMPAIGN_DARK     ((GameStateFactory)0x004C2DF0) /* CStateCampaignDark */
#define STATE_LOBBY_MAP_SETTINGS ((GameStateFactory)0x004D18F0) /* CStateLobbyMapSettings */
/* rebuilt states: their factories (hooked, so the original addresses can stay in the list) */
#define STATE_LOCAL_TYPE        ((GameStateFactory)0x004D4560) /* CStateLocalType */
#define STATE_CAMPAIGN_3X3      ((GameStateFactory)0x004C2A10) /* CStateCampaign3X3 */
#define STATE_BRIEFING          ((GameStateFactory)0x004C0EB0) /* CStateBriefing */
#define STATE_END_STATISTIC     ((GameStateFactory)0x004C3ED0) /* CStateEndStatistic */
#define STATE_LOAD_TYPE         ((GameStateFactory)0x004CB930) /* CStateLoadType ("Load Game" in the main menu) */
#define STATE_LOAD_GAME         ((GameStateFactory)0x004CAB50) /* CStateLoadGame, param = kind of save */


/* Main screen menu table built by S4R_BuildMainScreen: [button row][add-on combination] */
namespace game::states {
struct MenuEntry { int command; int textId; uint8_t visible; uint8_t pad[3]; };
}
#define g_mainMenu              ((MenuEntry (*)[16])0x00A158A8) /* [12][16] */
#define g_mainMenuCombo         GAME_VAR(int, 0x00A161A8)     /* 1 MD1 | 2 AddOn | 4 MD2 | 8 MD3 */

/* main menu dialogs */
#define g_networkErrorText      ((MsvcString *)0x00A15890)   /* std::string shown by the error dialog (0x14) */
#define g_currentDialog         GAME_VAR(int, 0x007B774C)
#define g_setupFlags            GAME_VAR(uint8_t, 0x00A15880) /* bit 0: add-on content available */
#define g_lobbyScroll           GAME_VAR(int, 0x00A0A538)
#define g_lobbySessionCount     GAME_VAR(int, 0x007B75DC)
#define g_lobbySessions         GAME_VAR(char **, 0x007B75E4)
#define g_lobbyRows             ((const int (*)[5])0x005FD62C)  /* [8][5] control ids per session row */
#define g_menuRenderInit        GAME_VAR(uint8_t, 0x007B8754)  /* function-static guard of CStateMainMenu::Run */
#define g_menuLastRender        GAME_VAR(DWORD, 0x007B8758)

/* ===================================================================== */
/* Original functions that are still called (not rebuilt)                 */
/* ===================================================================== */
#define FUN_00582300_ShowVersionTxt         ((void (CC_CDECL *)(void))0x00582300)   /* uses C++ try/catch */
#define FUN_004e30e0_CpuSpeed               ((uint32_t *(CC_CDECL *)(uint32_t *, int))0x004E30E0)  /* CPU speed (timing loops), boundary */
/* shutdown: the sort of the object registry's vector of pointers (0x59B4C0 with 0x59B700 insertion sort for short
   ranges, 0x59B770 partition, 0x59B7C0; a std::sort-style routine, read only in part: the comparison was not checked).
   Kept as a direct call: the sort only orders the pointers, which the exit routine (0x59B430) frees one by one. */
#define FUN_0059b4c0                        ((void (CC_THISCALL *)(void *))0x0059B4C0)
/* CBuildingSupplyPriority kind initializers (CBuildingSupplyPriority.cpp): still original, the helpers the
   initializers call (the arguments are the words of the generated code; the helper's ret N gives the count) */
#define FUN_00488b30 ((uint32_t (CC_THISCALL *)(uint32_t))0x00488B30)
#define FUN_0048cc50 ((uint32_t (CC_THISCALL *)(uint32_t, uint32_t, uint32_t, uint32_t))0x0048CC50)
#define FUN_0048cee0 ((uint32_t (CC_THISCALL *)(uint32_t, uint32_t, uint32_t))0x0048CEE0)
#define FUN_0048cb60 ((uint32_t (CC_THISCALL *)(uint32_t, uint32_t, uint32_t))0x0048CB60)
#define FUN_0048c520 ((uint32_t (CC_THISCALL *)(uint32_t, uint32_t, uint32_t))0x0048C520)
#define FUN_0048c9c0 ((uint32_t (CC_THISCALL *)(uint32_t, uint32_t, uint32_t))0x0048C9C0)
#define FUN_0048c8c0 ((uint32_t (CC_THISCALL *)(uint32_t, uint32_t, uint32_t))0x0048C8C0)
#define FUN_0048c370 ((uint32_t (CC_THISCALL *)(uint32_t, uint32_t))0x0048C370)
#define FUN_0048c5d0 ((uint32_t (CC_THISCALL *)(uint32_t, uint32_t))0x0048C5D0)
#define FUN_0048cc80 ((uint32_t (CC_THISCALL *)(uint32_t, uint32_t))0x0048CC80)
/* CGameStateHandler */
#define FUN_004e4180_ExtraCD_LoadGuiSet     ((void (CC_THISCALL *)(IExtraCD *, const char *))0x004E4180)
/* CMapFile (io/CMapFile.hpp, the save and map chunk file): 0x480 bytes, used on the stack of the callers */
#define CHUNKFILE_SIZE                      sizeof(CMapFile)
#define CHUNKFILE(p)                        ((CMapFile *)(p))
/* the chunk finder of CMapFile (io/CMapFile_Read.cpp calls it): (this, id, a, &extra, &size) -> data, still original.
   Scope cut, not rebuilt: 874 bytes with the cache of decoded chunks; its tree iterators (0x405500, 0x405190) and the
   reference count it bumps in the cache-hit path are not understood yet */
#define FUN_004043e0_CMapFile_FindChunk     ((uint8_t *(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t *, uint32_t *))0x004043E0)
#define FUN_004e9f00_SystemHandler_ctor     ((void *(CC_THISCALL *)(void *))0x004E9F00)
#define FUN_004eb620                        ((bool (CC_CDECL *)(void))0x004EB620)
#define FUN_0057c6b0_NetGame_ctor           ((void *(CC_THISCALL *)(void *, int))0x0057C6B0)
#define FUN_0057c730_NetGame_Start          ((bool (CC_THISCALL *)(void *, int, int, int, const char *))0x0057C730)
/* menu helpers */
#define FUN_004d56c0_GetManualPath          ((MsvcString * (CC_CDECL *)(MsvcString *))0x004D56C0)  /* returns std::string */
#define FUN_004d5800_GetTipsPath            ((MsvcString * (CC_CDECL *)(MsvcString *))0x004D5800)
#define MainScreenErrorDialogProc           ((GuiDialogProc)0x0053EF70) /* dialog 0x14 */

/* configuration manager internals (CConfigManager.cpp) */
#define g_pConfigManager        GAME_VAR(CConfigManager *, 0x00A32B6C)   /* singleton behind GetConfig / g_pConfig */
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
#define game_operator_plus      ((MsvcString * (CC_CDECL *)(MsvcString *, const char *, const MsvcString *))0x005B013C)

/* ===================================================================== */
/* Rebuilt functions                                                      */
/* ===================================================================== */
#define S4R_STATIC_PUSH_STATE

/* startup.cpp */
extern "C" void CC_CDECL S4R_Trace(const char *fmt, ...);                                    /* 0x4f69b0 */
bool  CC_FASTCALL S4R_GetFileVersion(const char *path, DWORD *pMS, DWORD *pLS);              /* 0x583710 */
bool  CC_CDECL    S4R_IsDirectory(const char *path);                                          /* 0x5836e0 */
void  CC_CDECL    S4R_FixupWorkingDirectory();                                                /* 0x583500 */
void  CC_CDECL    S4R_FormatModuleBuildDate(char *buf, int size, HMODULE module);             /* 0x583650 */
void  CC_CDECL    S4R_ReadSerialNumber();                                                     /* 0x583480 */
bool  CC_CDECL    S4R_ParseCommandLine(bool keepProgramName);                                 /* 0x583280 */
int   CC_CDECL    S4R_CountCommandLineArgs(const char *cmdLine);                              /* 0x5833c0 */
void  CC_CDECL    S4R_FreeCommandLine();                                                      /* 0x583440 */
bool  CC_CDECL    S4R_CheckSystem(bool traceInfo);                                            /* 0x4e2a70 */
bool  CC_CDECL    S4R_HasWinsock2();                                                          /* 0x57e5d0 (game/net/Winsock.cpp) */
void *CC_CDECL    S4R_GrabScreen(void *buffer, BITMAPINFO *info, int *width, UINT *height, int bpp, char flipped); /* 0x4e0a90 (game/Screenshot.cpp) */
void  CC_CDECL    S4R_SaveScreenshot();                                                       /* 0x4e0660 (game/Screenshot.cpp) */
/* SystemInfo.cpp: the system checks CheckSystem calls, the CPU detection (CPUID) and the trace of it */
bool     CC_CDECL S4R_CheckOS();                    /* 0x4e2d70 */
bool     CC_CDECL S4R_IsSupportedOS();              /* 0x4e2b60 */
bool     CC_CDECL S4R_CheckCPU();                   /* 0x4e2f80 */
bool     CC_CDECL S4R_CheckMemory();                /* 0x4e3080 */
bool     CC_CDECL S4R_CheckSystemStub();            /* 0x4e30d0 */
void     CC_CDECL S4R_TraceSystemInfo();            /* 0x4e2b90 */
bool     CC_CDECL S4R_CpuidSupported();             /* 0x4e36f0 */
uint32_t CC_CDECL S4R_CpuFeatures();                /* 0x4e3520 */
void     CC_CDECL S4R_ShowFatalError(const char *text); /* 0x5824d0 */
void     CC_CDECL S4R_CountResolutions();           /* 0x4e9060 (CGameStateHandler_Render.cpp) */
bool     CC_CDECL S4R_InitRTCompiler();             /* 0x4eca70 (game/RTComp.cpp) */
void     CC_CDECL S4R_PlayGuiSound(int sound, int flag); /* 0x57d390 (resources/GuiSound.cpp) */
void  CC_CDECL    S4R_ClearReadOnly(const char *dir, const char *pattern);                    /* 0x583090 */
void  CC_CDECL    S4R_ClearReadOnlyGfxFiles();                                                /* 0x583060 */
void  CC_CDECL    S4R_CreateEventEngine();                                                    /* 0x583170 */
int   CC_CDECL    S4R_GetSystemLanguage();                                                    /* 0x5825a0 */
bool  CC_CDECL    S4R_RegisterLibraries();                                                    /* 0x4ec100 */
CTextManager *CC_CDECL S4R_CreateTextManager(int language);                                   /* 0x4f5650 */
ATOM  CC_CDECL    S4R_RegisterWindowClass(HINSTANCE hInstance);                               /* 0x581c00 */
bool  CC_CDECL    S4R_RegisterConfigTables();                                                 /* 0x4ebd70 */
void  CC_CDECL    S4R_ApplyConfigOverrides();                                                 /* 0x4e8ff0 */

/* winmain.cpp */
int   CC_STDCALL  S4R_WinMain(HINSTANCE hInstance, HINSTANCE hPrev, LPSTR cmdLine, int nShow); /* 0x582800 */


/* CExtraCD.cpp */
void  CC_THISCALL S4R_RandomizeRaces(void *self);                                             /* 0x4ce490 */

/* CStateMainMenu.cpp */
void  CC_CDECL    S4R_BuildMainScreen();                                                      /* 0x53f1d0 */
bool  CC_CDECL    S4R_CreateGuiEngine(void *guiSet);                                          /* 0x4d6050 */
bool  S4R_CreateGuiEngineWith(void *guiSet, int dialog, GuiDialogProc proc);                  /* shared body */
void  S4R_LoadStartScreensGuiSet();                                                           /* shared by 0x4d59c0, 0x4c2030, 0x4c43e0 */

/* CConfigManager.cpp */
CConfigManager *CC_CDECL S4R_GetConfig();                                                     /* 0x5994e0 */
void  CC_CDECL    S4R_LoadConfigFile(const char *name, const char *section);                  /* 0x4ebec0 */
void  CC_CDECL    S4R_LoadConfigFiles();                                                      /* 0x4ebf70 */
bool  CC_CDECL    S4R_CreateTextManagerFromConfig();                                          /* 0x4ec0d0 */
void  CC_CDECL    S4R_SaveGameSettings();                                                     /* 0x4bf870 */
void  CC_CDECL    S4R_ReadSettings();                                                         /* 0x4e8490 */
void  CC_CDECL    S4R_SetPlayerName(MsvcWString name);                                        /* 0x4e90a0 */
void  CC_CDECL    S4R_LoadAINames();                                                          /* 0x4e9220 */
#define CONFIG_VAR(n, thunk, bytes, var, section, key, def, guard, bit) void CC_CDECL S4R_ConfigVarInit_##n();
#include "config/configvars.inc"
#undef CONFIG_VAR

/* CStateMainMenu.cpp */
void  CC_CDECL    S4R_OpenStartScreens();                                                     /* 0x4d59c0 */
void  S4R_OpenStartScreensWith(int dialog, GuiDialogProc proc);                               /* 0x4d59c0 and its copies */
bool  CC_CDECL    S4R_MainScreenDialogProc(int event, int ctrl, int param);                   /* 0x540420 */
void  CC_CDECL    S4R_InitGameSetupDialog();                                                  /* 0x53d8f0 */
void  CC_CDECL    S4R_UpdateLobbyList();                                                      /* 0x532e70 */

/* game/net/Winsock.cpp: FreeLibrary of the Winsock handle (0x57e9a0), called by CGameStateHandler::Shutdown */
void  CC_CDECL    S4R_UnloadWinsock();
/* CGameStateHandler.cpp: send a menu command to the current state (CEvn_Event built like the game's inline code) */
void S4R_SendCommand(unsigned type, unsigned wParam = 0, unsigned lParam = 0);
/* test switch (not part of the original): S4REBUILD_MAP=campaign,mission (1-based) reads the env var and returns
   the briefing parameter of that mission; the briefing then sends its OK once (CStateBriefing.cpp) */
bool S4R_AutoStartBriefingParam(int *param);
/* test switch: S4REBUILD_MAP=<map file> starts that map at once (CStateBriefing.cpp); false when not set */
bool S4R_StartMapFromEnv();

/* CStateLocalType.cpp */
int   CC_CDECL    S4R_GetCampaignProgress(int campaign);                                      /* 0x4e9470 */
bool  CC_CDECL    S4R_LocalTypeDialogProc(int event, int ctrl, int param);                    /* 0x53cad0 */
void  CC_CDECL    S4R_InitLocalTypeDialog();                                                  /* 0x53ca30 */
bool  CC_CDECL    S4R_Campaign3X3DialogProc(int event, int ctrl, int param);                  /* 0x533de0 */
void  CC_CDECL    S4R_InitCampaign3X3Dialog();                                                /* 0x533bf0 */
bool  CC_CDECL    S4R_BriefingDialogProc(int event, int ctrl, int param);                     /* 0x534570 */
void  CC_CDECL    S4R_InitBriefingDialog();                                                   /* 0x534460 */
bool  CC_CDECL    S4R_EndStatisticDialogProc(int event, int ctrl, int param);                 /* 0x541980 */

/* CLogic.cpp (CLogic: CLogic.hpp) */
int CC_CDECL     S4R_NeighbourX(int x, int dir); /* 0x4b2980 */
int CC_CDECL     S4R_NeighbourY(int y, int dir); /* 0x4b29b0 */
int CC_CDECL     S4R_RandomDirection();          /* 0x4b29e0 */

/* CSavegame.cpp */
bool  CC_CDECL    S4R_WriteSave(const MsvcString *name); /* 0x4e5d10 */
void  CC_CDECL    S4R_WriteSection(CMapFile *f, const char *name, const char *alt); /* 0x4e5c50 */
void  CC_CDECL    S4R_WriteObject(CMapFile *f, unsigned id, unsigned a, void *obj, const char *name, const char *alt); /* 0x4e5cd0 */
bool  CC_CDECL    S4R_SaveCurrent(CMapFile *f); /* 0x4e7270 */
bool  CC_CDECL    S4R_SaveWorld(CMapFile *f);   /* 0x4025c0 */
void  CC_THISCALL S4R_Animals_Save(void *self, CMapFile *f); /* 0x414ea0 */
void  CC_THISCALL S4R_Piles_Save(void *self, CMapFile *f);   /* 0x41ad60 */
void  CC_THISCALL S4R_Vehicles_Save(void *self, CMapFile *f); /* 0x46b7a0 */
void  CC_THISCALL S4R_DecoObjects_Save(void *self, CMapFile *f); /* 0x40e120 */
void  CC_THISCALL S4R_FlyingEntities_Save(void *self, CMapFile *f); /* 0x46ee00 */
void  CC_THISCALL S4R_Settlers_Save(void *self, CMapFile *f); /* 0x454b30 */
void  CC_THISCALL S4R_Buildings_Save(void *self, CMapFile *f); /* 0x423f30 */
void  CC_THISCALL S4R_MapObjects_Save(void *self, CMapFile *f); /* 0x475610 */
void  CC_THISCALL S4R_EcoSectors_Save(void *self, CMapFile *f); /* 0x4a0140 */

/* CGameRun.cpp */
bool  CC_CDECL    S4R_GameRun_Run();                                                          /* 0x4e5030: one game tick */
void  CC_CDECL    S4R_UpdateCamera();                     /* 0x4e4bd0 */
bool  CC_CDECL    S4R_CheckPlayTimeReminder();            /* 0x4caf90 */
void  CC_CDECL    S4R_UpdatePlayerColors();               /* 0x4f0bc0 */
void  CC_CDECL    S4R_ApplyClassMask(unsigned mask);     /* 0x4f0b70 */
void  CC_THISCALL S4R_Stub_00476CF0(void *self, unsigned arg); /* 0x476cf0 */

/* CStateGame_Run.cpp */
bool  CC_CDECL    S4R_ExtrasDialogProc(int event, int ctrl, int param);                       /* 0x56f1d0 */
bool  CC_CDECL    S4R_QuitDialogProc(int event, int ctrl, int param);                         /* 0x564390 */
void  CC_CDECL    S4R_InitQuitDialog();                                                       /* 0x564360 */

/* CGameStateHandler_Render.cpp */
bool  CC_CDECL    S4R_InitGfxEngine();                                                        /* 0x4ec130 */
bool  CC_CDECL    S4R_SetupRenderConfig(bool rebuild, bool allowGuiMode);                     /* 0x4ec270 */
bool  CC_CDECL    S4R_InitGfxManager();                                                       /* 0x4ec900 */
bool  CC_CDECL    S4R_CheckGfxMode(int mode);                                                 /* 0x4ecbc0 */
bool  CC_CDECL    S4R_SetGuiGfxMode(int mode);                                                /* 0x4ecc90 */
void  CC_CDECL    S4R_SetWindowStyles();                                                      /* 0x4ed2b0 */
SGfxObjectInfo *CC_FASTCALL S4R_GfxObjectInfo(unsigned id, int unused);                       /* 0x476d00 */
SGfxColor      *CC_FASTCALL S4R_GfxMiniMapColor(unsigned cell);                               /* 0x402dd0 */
void            CC_FASTCALL S4R_GfxIconSelect(int list);                                      /* 0x402f20 */
uint8_t         CC_FASTCALL S4R_GfxIconGet(unsigned key);                                     /* 0x402f30 */
int             CC_FASTCALL S4R_GfxOwnerId(int cell);                                         /* 0x402f90 */

/* CSoundManager.cpp (CSoundManager and its hook targets: CSoundManager.hpp) */
bool  CC_CDECL    S4R_InitSoundEngine();                                                     /* 0x4ec7b0 */
bool  CC_CDECL    S4R_InitSoundManager();                                                     /* 0x4ecb50 */
/* the in-game info dialog (game/states/CStateGame_InfoDialog.cpp): the message procedure 0x53EF70 and its texts 0x53EF00 */
bool  CC_CDECL    S4R_InGameInfoDialog(int msg, int wParam, int lParam);
void  CC_CDECL    S4R_InGameInfoDialog_UpdateTexts();
void  CC_CDECL    S4R_GuiSound(int which);                                                    /* 0x5723d0: 0 hover off, 1 hover on, 2 click, ... */

/* CGameSettings.cpp (CGameSettings and its hook targets: CGameSettings.hpp) */
extern "C" {
bool        CC_CDECL S4R_ShowHtml(MsvcString file, MsvcString params);                        /* 0x4ed430 */
MsvcString *CC_CDECL S4R_FileTitle(MsvcString *out, const MsvcString *path);                  /* 0x4efdf0 */
}

/* CGfxManager.cpp (CGfxManager and its hook targets: CGfxManager.hpp) */
void *CC_STDCALL S4R_GfxReload(int what, bool high, bool software);                           /* 0x587be0 */

/* diagnostics of the rebuild itself */
void S4R_Log(const char *fmt, ...);

#endif
