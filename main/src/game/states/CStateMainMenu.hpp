/* game/states/CStateMainMenu.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEMAINMENU_HPP
#define S4R_CSTATEMAINMENU_HPP

#include "engine/ForBuild.hpp"
#include "msvc6.h"
#include "s4.h"
#include "game/states/CGameState.hpp"

/* main menu, CStateMainMenu.cpp; 0x10 bytes, vtable 0x5D9904 in the original */
namespace game::states::menus {
class CStateMainMenu : public CGameState {
public:
    explicit CStateMainMenu(int param);                /* 0x4d4aa0 */
    ~CStateMainMenu() override;                        /* 0x4d5150 (deleting: 0x4d5130) */
    bool Run() override;                               /* 0x4d5940 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;   /* 0x4d51a0 */
    static CGameState *CC_CDECL Create(int param);     /* 0x4d4a40: the state factory */
    static int &MainMenuCombo() { return GAME_VAR(int, EXE_ADDRESS(0x00A161A8)); } /* 1 MD1 | 2 AddOn | 4 MD2 | 8 MD3 */
    static uint8_t &MenuRenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B8754)); } /* function-static guard of Run */
    static DWORD &MenuLastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B8758)); }
    /* the dialog id of the open setup / map screen (set by the menus and the lobby's map settings) */
    static int &CurrentDialog() { return GAME_VAR(int, EXE_ADDRESS(0x007B774C)); }
    /* main menu table built by S4R_BuildMainScreen: [button position][add-on combination] of {command, text id,
       visible}. 2.50.1516 has [12][16]; 2.50.1508, without Mission CD 3, [11][8] */
    static int MenuPositionCount() { return engine::ForBuild(12, 11); }
    static int MenuCombinationCount() { return engine::ForBuild(16, 8); }
    static MenuEntry &MainMenu(int position, int combination)
    {
        return reinterpret_cast<MenuEntry *>(EXE_ADDRESS(0x00A158A8))[position * MenuCombinationCount() + combination];
    }
    /* [8][5] control ids per session row */
    static const int (*LobbyRows())[5] { return reinterpret_cast<const int (*)[5]>(EXE_ADDRESS(0x005FD62C)); }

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

#endif
