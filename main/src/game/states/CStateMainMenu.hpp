/* game/states/CStateMainMenu.hpp - part of the rebuilt S4_Main.exe */
#pragma once

#include "game/LobbyScreenState.hpp"
#include "msvc6.h"
#include "game/states/menus/MenuEntry.hpp"
#include "game/states/CGameState.hpp"
#include "engine/GuiDialog.hpp"

/* main menu, CStateMainMenu.cpp; 0x10 bytes, vtable 0x5D9904 in the original */
namespace game::states::menus {
class CStateMainMenu final : public CGameState {
public:
    explicit CStateMainMenu(int param);                /* 0x4d4aa0 */
    ~CStateMainMenu() override;                        /* 0x4d5150 (deleting: 0x4d5130) */
    bool Run() override;                               /* 0x4d5940 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;   /* 0x4d51a0 */
    static CGameState *CC_CDECL Create(int param);     /* 0x4d4a40: the state factory */
    static int &MainMenuCombo() { static int value{}; return value; } /* 1 MD1 | 2 AddOn | 4 MD2 | 8 MD3 */
    static uint8_t &MenuRenderInit() { static uint8_t value{}; return value; } /* function-static guard of Run */
    static DWORD &MenuLastRender() { static DWORD value{}; return value; }
    /* the dialog id of the open setup / map screen (set by the menus and the lobby's map settings) */
    static engine::GuiDialog &CurrentDialog() { return ::game::LobbyScreenState::Instance().mainMenuDialog; }
    /* main menu table built by S4R_BuildMainScreen: [button position][add-on combination] of {command, text id,
       visible}, [12][16] */
    static int MenuPositionCount() { return 12; }
    static int MenuCombinationCount() { return 16; }
    static MenuEntry &MainMenu(int position, int combination)
    {
        static_assert(sizeof(MenuEntry) == 12, "MenuEntry");
        static MenuEntry table[12 * 16]{};
        return table[position * MenuCombinationCount() + combination];
    }
    /* [8][5] control ids per session row */
    static constexpr int kLobbyRows[8][5] = {
        {2277, 2314, 2285, 2301, 2293},
        {2278, 2315, 2286, 2302, 2294},
        {2279, 2316, 2287, 2303, 2295},
        {2280, 2317, 2288, 2304, 2296},
        {2281, 2318, 2289, 2305, 2297},
        {2282, 2319, 2290, 2306, 2298},
        {2283, 2320, 2291, 2307, 2299},
        {2284, 2321, 2292, 2308, 2300},
    };
    static const int (*LobbyRows())[5] { return kLobbyRows; }

    int     m_param;       /* +4: sub-menu to open right away (0 = main screen) */
    uint8_t m_leave;       /* +8: Run() returns false when set */
    int     m_keySequence; /* +0xc: progress of the installation-check key combination */
};
}
::game::states::menus::CStateMainMenu *CC_THISCALL S4R_MainMenuState_ctor(::game::states::menus::CStateMainMenu *self, int param);
::game::states::menus::CStateMainMenu *CC_THISCALL S4R_MainMenuState_DeletingDtor(::game::states::menus::CStateMainMenu *self, int flags);
void CC_THISCALL S4R_MainMenuState_dtor(::game::states::menus::CStateMainMenu *self);
bool CC_THISCALL S4R_MainMenuState_HandleEvent(::game::states::menus::CStateMainMenu *self, const engine::CEvn_Event *ev);
bool CC_THISCALL S4R_MainMenuState_Run(::game::states::menus::CStateMainMenu *self);

/* the URLs of the manual and the tips (0x4D56C0, 0x4D5800): the hidden out pointer is the first argument, CDECL */
msvc6::MsvcString *CC_CDECL S4R_GetManualPath(msvc6::MsvcString *out);
msvc6::MsvcString *CC_CDECL S4R_GetTipsPath(msvc6::MsvcString *out);

#include "engine/IGuiEngine.hpp"

/* CStateMainMenu.cpp */
void  CC_CDECL    S4R_BuildMainScreen();                                                      /* 0x53f1d0 */
bool  CC_CDECL    S4R_CreateGuiEngine(void *guiSet);                                          /* 0x4d6050 */
bool  S4R_CreateGuiEngineWith(void *guiSet, engine::GuiDialog dialog, GuiDialogProc proc);                  /* shared body */
void  S4R_LoadStartScreensGuiSet();                                                           /* shared by 0x4d59c0, 0x4c2030, 0x4c43e0 */
/* CStateMainMenu.cpp */
void  CC_CDECL    S4R_OpenStartScreens();                                                     /* 0x4d59c0 */
void  S4R_OpenStartScreensWith(engine::GuiDialog dialog, GuiDialogProc proc);                               /* 0x4d59c0 and its copies */
bool  CC_CDECL    S4R_MainScreenDialogProc(int event, int ctrl, int param);                   /* 0x540420 */
void  CC_CDECL    S4R_InitGameSetupDialog();                                                  /* 0x53d8f0 */
void  CC_CDECL    S4R_UpdateLobbyList();                                                      /* 0x532e70 */
