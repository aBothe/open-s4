/* game/states/CStateVictoryScreen.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEVICTORYSCREEN_HPP
#define S4R_CSTATEVICTORYSCREEN_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The victory screen (state factory 0x4DD7F0, vtable 0x5DA578; 4 bytes) after winning a mission (dialog 0xC of
   the start screens, its dialog procedure 0x540B80 is original). Any key or mouse click ends it. */
namespace game::states::menus {
class CStateVictoryScreen : public CGameState {
public:

    static int &Param() { return GAME_VAR(int, 0x007B8950); } /* the parameter the state was created with */
    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, 0x007B8956); }
    static DWORD &LastRender() { return GAME_VAR(DWORD, 0x007B8958); }

    explicit CStateVictoryScreen(int param);          /* 0x4dd850 */
    ~CStateVictoryScreen() override;                  /* 0x4dd900 (deleting: 0x4dd8e0) */
    bool Run() override;                              /* 0x4dd990 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4dd960 */
    void Open();                                      /* 0x4dda00 */
    bool CreateGui(void *guiSet);                     /* 0x4ddca0, a copy of 0x4d6050 for dialog 0xC */
    static CGameState *CC_CDECL Create(int param);    /* 0x4dd7f0 */
};
}
::game::states::menus::CStateVictoryScreen *CC_THISCALL S4R_CStateVictoryScreen_ctor(::game::states::menus::CStateVictoryScreen *self, int param);
::game::states::menus::CStateVictoryScreen *CC_THISCALL S4R_CStateVictoryScreen_DeletingDtor(::game::states::menus::CStateVictoryScreen *self, int flags);
void CC_THISCALL S4R_CStateVictoryScreen_dtor(::game::states::menus::CStateVictoryScreen *self);
bool CC_THISCALL S4R_CStateVictoryScreen_Run(::game::states::menus::CStateVictoryScreen *self);
bool CC_THISCALL S4R_CStateVictoryScreen_HandleEvent(::game::states::menus::CStateVictoryScreen *self, const engine::CEvn_Event *ev);
void CC_THISCALL S4R_CStateVictoryScreen_Open(::game::states::menus::CStateVictoryScreen *self);
bool CC_THISCALL S4R_CStateVictoryScreen_CreateGui(::game::states::menus::CStateVictoryScreen *self, void *guiSet);

#endif
