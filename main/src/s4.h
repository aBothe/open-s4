/*
 * s4.h - address map of S4_Main.exe (Settlers IV Gold, file timestamp 3F8BE5BB, 2003-10-14)
 *
 * Everything listed here still lives in the original executable: global
 * variables, imports, and the functions that have NOT been rebuilt (they keep
 * their Ghidra-style names, FUN_xxxxxxxx, where their purpose is unknown).
 * The rebuilt free functions are declared at the bottom. The class headers it still includes are trimmed as globals get owners.
 *
 * Every class has its own header, <folder>/<ClassName>.hpp. s4.h does not include the class
 * headers: each .cpp (and header) includes the ones it uses, by path. The headers hold the
 * interfaces of the engine DLLs and of original classes, whose inline members call the original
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
namespace engine { void S4R_GfxInstallRenderHooks(); }

#include "msvc6.h"
#include "msvc6_heap.h"
#include "engine/ScreenMode.hpp"

namespace game::states::menus { struct SaveEntry; }

/* Forward declarations of the types the declarations below use by pointer or reference (their headers are
 * included by the .cpp files that use them). GuiDialogProc is the typedef of engine/IGuiEngine.hpp. */
namespace io { class CMapFile; }
namespace resources { class CTextManager; }
namespace config { class CConfigManager; }
struct SGfxColor;
struct SGfxObjectInfo;
typedef bool(CC_CDECL *GuiDialogProc)(int event, int ctrl, int param);

#define S4_MAIN_TIMESTAMP 0x3F8BE5BBu


/* ===================================================================== */
/* Classes                                                                */
/* ===================================================================== */





#include "game/script/ScriptFileChecks.hpp"
#include "game/map/MapCells.hpp"
#include "game/ecosector/SectorTables.hpp"
#include "game/script/ScriptLoader.hpp"
#include "game/animals/AnimalSpots.hpp"
#include "game/simulation/ObjectIds.hpp"
#include "game/animals/AnimalCreate.hpp"

/* "scalar deleting destructor" virtual call of an object of the original code: obj->~T(); operator delete(obj) */
#define CppDeleteObject(obj, slot) ((void (CC_THISCALL *)(void *, int))VFUNC(obj, slot))(obj, 1)

/* ===================================================================== */
/* Global variables                                                       */
/* ===================================================================== */
/* The application globals (instance, main window, versions, display values): SAppGlobals.hpp
 * The command line (argc, argv): SCommandLine.hpp
 * The Winsock library handle: game/net/SWinsockLibrary.hpp
 * The system information block at 0x7B8AD8 (OS type, MMX, Winsock 2 flag, memory, CPU): SSystemInfo.hpp */
/* Add-on objects created by CGameStateHandler::Init */

/* Settings: the GAMESETTINGS values are CConfigManager's statics (config/CConfigManager.hpp), from 0x7B8B80 to 0x7B8E68 */

/* Objects reached through global pointers: engine::SDisplayInfo (engine/SDisplayInfo.hpp), addons::SStartScreens
   (addons/SStartScreens.hpp) */

/* the state handler's globals (CGameStateHandler, StateList: accessors in their headers) */
/* the save list (CStateLoadGame.cpp); 0x7B65F0 is the lParam of the GUI commands 0x26B / 0x26C after saving; the globals
   are CStateLoadGame's and CGameStateHandler's statics: SaveListGlobals::saveName and CStateLoadGame::SaveTable() */

/* The settings of the game to be started (CGameSettings? object of 0x4C4 bytes) */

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
/* main menu dialogs (the main menu's and the lobby's globals are CStateMainMenu's and CStateLobbyConnect's statics:
   CStateMainMenu::MainMenu(), LobbyRows(), CurrentDialog(); the error text is game::SErrorDialogText::Text()) */

/* ===================================================================== */
/* Original functions that are still called (not rebuilt)                 */
/* ===================================================================== */
/* CGameStateHandler */
/* CMapFile (io/CMapFile.hpp, the save and map chunk file): 0x480 bytes, used on the stack of the callers */
#define CHUNKFILE_SIZE                      sizeof(io::CMapFile)
#define CHUNKFILE(p)                        ((io::CMapFile *)(p))
/* menu helpers */
bool CC_CDECL S4R_InGameInfoDialog(int msg, int wParam, int lParam); /* 0x53EF70: dialog 0x14 */
#define MainScreenErrorDialogProc           ((GuiDialogProc)S4R_InGameInfoDialog)

/* configuration manager internals (CConfigManager.cpp): config::CConfigManager's PlayerNameW(), AiNames(), AiNamesEnd(), URLs */
#define game_operator_plus      msvc6::OperatorPlusCStrLeft

/* ===================================================================== */
/* Rebuilt functions                                                      */
/* ===================================================================== */
#define S4R_STATIC_PUSH_STATE

/* startup.cpp */
extern "C" void CC_CDECL S4R_Trace(const char *fmt, ...);                                    /* 0x4f69b0 */
extern "C" void CC_CDECL S4R_TraceLevel(int level, const char *fmt, ...);                    /* 0x47fa70 */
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
void  CC_CDECL    S4R_SaveJpegScreenshot(msvc6::MsvcString name);                           /* 0x4e0800 (game/Screenshot.cpp) */
/* SystemInfo.cpp: the system checks CheckSystem calls, the CPU detection (CPUID) and the trace of it */
bool     CC_CDECL S4R_CheckOS();                    /* 0x4e2d70 */
bool     CC_CDECL S4R_IsSupportedOS();              /* 0x4e2b60 */
bool     CC_CDECL S4R_CheckCPU();                   /* 0x4e2f80 */
bool     CC_CDECL S4R_CheckMemory();                /* 0x4e3080 */
bool     CC_CDECL S4R_CheckSystemStub();            /* 0x4e30d0 */
void     CC_CDECL S4R_TraceSystemInfo();            /* 0x4e2b90 */
bool     CC_CDECL S4R_CpuidSupported();             /* 0x4e36f0 */
uint32_t CC_CDECL S4R_CpuFeatures();                /* 0x4e3520 */
uint32_t *CC_CDECL S4R_CpuSpeed(uint32_t *out, int ms); /* 0x4e30e0 (cdecl; ret 0; returns out) */
void     CC_CDECL S4R_ShowFatalError(const char *text); /* 0x5824d0 */
void     CC_CDECL S4R_CountResolutions();           /* 0x4e9060 (CGameStateHandler_Render.cpp) */
bool     CC_CDECL S4R_InitRTCompiler();             /* 0x4eca70 (game/RTComp.cpp) */
void     CC_CDECL S4R_PlayGuiSound(int sound, int flag); /* 0x57d390 (resources/GuiSound.cpp) */
void  CC_CDECL    S4R_ClearReadOnly(const char *dir, const char *pattern);                    /* 0x583090 */
void  CC_CDECL    S4R_ClearReadOnlyGfxFiles();                                                /* 0x583060 */
void  CC_CDECL    S4R_CreateEventEngine();                                                    /* 0x583170 */
int   CC_CDECL    S4R_GetSystemLanguage();                                                    /* 0x5825a0 */
bool  CC_CDECL    S4R_RegisterLibraries();                                                    /* 0x4ec100 */
resources::CTextManager *CC_CDECL S4R_CreateTextManager(int language);                                   /* 0x4f5650 */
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
config::CConfigManager *CC_CDECL S4R_GetConfig();                                                     /* 0x5994e0 */
void  CC_CDECL    S4R_LoadConfigFile(const char *name, const char *section);                  /* 0x4ebec0 */
void  CC_CDECL    S4R_LoadConfigFiles();                                                      /* 0x4ebf70 */
bool  CC_CDECL    S4R_CreateTextManagerFromConfig();                                          /* 0x4ec0d0 */
void  CC_CDECL    S4R_SaveGameSettings();                                                     /* 0x4bf870 */
void  CC_CDECL    S4R_ReadSettings();                                                         /* 0x4e8490 */
void  CC_CDECL    S4R_SetPlayerName(msvc6::MsvcWString name);                                        /* 0x4e90a0 */
void  CC_CDECL    S4R_LoadAINames();                                                          /* 0x4e9220 */
#define CONFIG_VAR(n, thunk, bytes, var, section, key, def, guard, bit) void CC_CDECL S4R_ConfigVarInit_##n();
#include "config/configvars.inc"
#include "game/CGameSettings.hpp"
#include "game/net/CNetGame.hpp"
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
bool S4R_LoadSaveFromEnv(); /* S4REBUILD_LOAD=<name>: the save Save\<name>.exe at the start (SaveLoader.cpp) */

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
bool  CC_CDECL    S4R_WriteSave(const msvc6::MsvcString *name); /* 0x4e5d10 */
bool  CC_CDECL    S4R_ReadSave(const msvc6::MsvcString *name); /* 0x4e55f0 */
void  CC_CDECL    S4R_WriteSection(io::CMapFile *f, const char *name, const char *alt); /* 0x4e5c50 */
void  CC_CDECL    S4R_WriteObject(io::CMapFile *f, unsigned id, unsigned a, void *obj, const char *name, const char *alt); /* 0x4e5cd0 */
bool  CC_CDECL    S4R_SaveCurrent(io::CMapFile *f); /* 0x4e7270 */
bool  CC_CDECL    S4R_SaveWorld(io::CMapFile *f);   /* 0x4025c0 */
void  CC_THISCALL S4R_Animals_Save(void *self, io::CMapFile *f); /* 0x414ea0 */
void  CC_THISCALL S4R_Piles_Save(void *self, io::CMapFile *f);   /* 0x41ad60 */
void  CC_THISCALL S4R_Vehicles_Save(void *self, io::CMapFile *f); /* 0x46b7a0 */
void  CC_THISCALL S4R_DecoObjects_Save(void *self, io::CMapFile *f); /* 0x40e120 */
void  CC_THISCALL S4R_FlyingEntities_Save(void *self, io::CMapFile *f); /* 0x46ee00 */
void  CC_THISCALL S4R_Settlers_Save(void *self, io::CMapFile *f); /* 0x454b30 */
void  CC_THISCALL S4R_Buildings_Save(void *self, io::CMapFile *f); /* 0x423f30 */
void  CC_THISCALL S4R_MapObjects_Save(void *self, io::CMapFile *f); /* 0x475610 */
void  CC_THISCALL S4R_EcoSectors_Save(void *self, io::CMapFile *f); /* 0x4a0140 */

/* CGameRun.cpp */
bool  CC_CDECL    S4R_GameRun_Run();                                                          /* 0x4e5030: one game tick */
void  CC_CDECL    S4R_UpdateCamera();                     /* 0x4e4bd0 */
bool  CC_CDECL    S4R_CheckPlayTimeReminder();            /* 0x4caf90 */
void  CC_CDECL    S4R_UpdatePlayerColors();               /* 0x4f0bc0 */
void  CC_CDECL    S4R_MiniMapPalette_Initialise();        /* 0x4f0a60 (game/MiniMapPalette.cpp) */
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
bool  CC_CDECL    S4R_CheckGfxMode(engine::ScreenMode::Id mode);                                                 /* 0x4ecbc0 */
bool  CC_CDECL    S4R_SetGuiGfxMode(engine::ScreenMode::Id mode);                                                /* 0x4ecc90 */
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
/* the message procedures of five GUI dialogs (game/states/InGameMessageDialogs.cpp): 0x528320, 0x52F840, 0x5541F0, 0x568400, 0x55E150 */
bool  CC_CDECL    S4R_Dialog0F_MessageProc(int msg, int wParam, int lParam);
bool  CC_CDECL    S4R_Dialog2B_MessageProc(int msg, int wParam, int lParam);
bool  CC_CDECL    S4R_Dialog1B_MessageProc(int msg, int wParam, int lParam);
bool  CC_CDECL    S4R_Dialog1F_MessageProc(int msg, int wParam, int lParam);
bool  CC_CDECL    S4R_BarDialog_MessageProc(int msg, int wParam, int lParam);
/* the message procedures of dialogs 0x2A (0x528760), 0x12 (0x52B210) and 0x14 (0x52CCC0), game/states/InGameMessageDialogs.cpp */
bool  CC_CDECL    S4R_Dialog2A_MessageProc(int msg, int wParam, int lParam);
bool  CC_CDECL    S4R_Dialog12_MessageProc(int msg, int wParam, int lParam);
bool  CC_CDECL    S4R_Dialog14_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of the in-game options dialog 0x26 (game/states/OptionsDialog26MessageProc.cpp): 0x5648B0 */
bool  CC_CDECL    S4R_OptionsDialog26_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of dialog 0x1E (game/states/Dialog1EMessageProc.cpp): 0x567D90 */
bool  CC_CDECL    S4R_Dialog1E_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of dialog 0x0E, the building site panel (game/states/Dialog0EMessageProc.cpp): 0x527C20 */
bool  CC_CDECL    S4R_Dialog0E_MessageProc(int msg, int wParam, int lParam);
bool  CC_CDECL    S4R_Dialog10_MessageProc(int msg, int wParam, int lParam);  /* 0x529560: race panel (object type 4) */
bool  CC_CDECL    S4R_Dialog11_MessageProc(int msg, int wParam, int lParam);  /* 0x52A760: trade statistic panel (object type 5) */
bool  CC_CDECL    S4R_Dialog2D_MessageProc(int msg, int wParam, int lParam);  /* 0x52D400: percent panel (object type 18) */
bool  CC_CDECL    S4R_Dialog19_MessageProc(int msg, int wParam, int lParam);  /* 0x56CCD0: value panel (object type 33) */
/* the message procedures of dialog 0x2C (game/states/Dialog2CMessageProc.cpp): 0x52DC30, and of dialog 0x29 (Dialog29MessageProc.cpp): 0x52ECC0 */
bool  CC_CDECL    S4R_Dialog2C_MessageProc(int msg, int wParam, int lParam);
bool  CC_CDECL    S4R_Dialog29_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of dialog 0x16, the barracks statistic (game/states/Dialog16MessageProc.cpp): 0x5271F0 */
bool  CC_CDECL    S4R_Dialog16_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of dialog 0x0D, the sub-panel of statistic type 28 sub type 4 (game/states/Dialog0DMessageProc.cpp): 0x559330 */
bool  CC_CDECL    S4R_Dialog0D_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of dialog 0x0A, the sub-panel of statistic type 28 sub type 2 (game/states/Dialog0AMessageProc.cpp): 0x557E30 */
bool  CC_CDECL    S4R_Dialog0A_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of dialog 0x2E, the sub-panel 0x0B of CGuiEventHandler::ReplaceSubPanel (game/states/Dialog2EMessageProc.cpp): 0x5532D0 */
bool  CC_CDECL    S4R_Dialog2E_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of dialog 0x0C, the sub-panel 0x0C of kSubPanels in CGuiEventHandler_Panels.cpp (game/states/Dialog0CMessageProc.cpp): 0x55A680 */
bool  CC_CDECL    S4R_Dialog0C_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of dialog 0x09, the sub-panel of statistic type 28 sub type 0 (game/states/Dialog09MessageProc.cpp): 0x554B10 */
bool  CC_CDECL    S4R_Dialog09_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of dialog 0x0B, the sub-panel of statistic type 28 sub type 1 (game/states/Dialog0BMessageProc.cpp): 0x555F30 */
bool  CC_CDECL    S4R_Dialog0B_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of the menu dialogs of a network game (game/states/NetworkMenuDialogMessageProc.cpp): 0x56D630 */
bool  CC_CDECL    S4R_NetworkMenuDialog_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of the menu dialogs of a local game (game/states/MenuDialogMessageProc.cpp): 0x562D60 */
bool  CC_CDECL    S4R_MenuDialog_MessageProc(int msg, int wParam, int lParam);
/* the message procedure of the initial dialog 0 of the in-game GUI (game/states/InGameDialog0MessageProc.cpp): 0x563590 */
bool  CC_CDECL    S4R_InGameDialog0_MessageProc(int msg, int wParam, int lParam);
bool  CC_CDECL    S4R_Dialog32_MessageProc(int msg, int wParam, int lParam); /* 0x54B4E0 (game/states/Dialog32MessageProc.cpp) */
void  CC_CDECL    S4R_GuiSound(int which);                                                    /* 0x5723d0: 0 hover off, 1 hover on, 2 click, ... */

/* CGameSettings.cpp (CGameSettings and its hook targets: CGameSettings.hpp) */
extern "C" {
bool        CC_CDECL S4R_ShowHtml(msvc6::MsvcString file, msvc6::MsvcString params);                        /* 0x4ed430 */
msvc6::MsvcString *CC_CDECL S4R_FileTitle(msvc6::MsvcString *out, const msvc6::MsvcString *path);                  /* 0x4efdf0 */
}

/* CGfxManager.cpp (CGfxManager and its hook targets: CGfxManager.hpp) */
void *CC_STDCALL S4R_GfxReload(int what, bool high, bool software);                           /* 0x587be0 */

/* diagnostics of the rebuild itself */
void S4R_Log(const char *fmt, ...);

#endif
