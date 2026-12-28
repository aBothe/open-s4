/* game/states/campaigns/CStateMDCampaigns.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEMDCAMPAIGNS_HPP
#define S4R_CSTATEMDCAMPAIGNS_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The Mission CD campaigns menu (factory 0x4D9DC0 = the menu's state, vtable 0x5D9E68, 4 bytes): the start screens
 * of the Mission CD (::addons::CMissionCD, dialog 0 of its screens, procedure 0x5462B0 rebuilt here). Its buttons send the
 * commands 0x1B5A-0x1B5F: back to the main menu (Esc too), and the states of the Mission CD's campaigns. */
namespace game::states::addons {
class CStateMDCampaigns : public CGameState {
public:

    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B883E)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B8840)); }
    static int &Progress() { return GAME_VAR(int, EXE_ADDRESS(0x007B451C)); } /* GetCampaignProgress(10) when the menu opens; meaning not known yet */

    explicit CStateMDCampaigns(int unused);            /* 0x4d9e10 */
    ~CStateMDCampaigns() override;                     /* 0x4d9ec0 (deleting: 0x4d9ea0) */
    bool Run() override;                               /* 0x4da1e0 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4d9f10 */
    void Open();                                       /* 0x4da250 */
    static CGameState *CC_CDECL Create(int unused);    /* 0x4d9db0 (the factory with the SEH frame) */
    static void InitButtons();                         /* 0x5461f0: the titles, the briefing button, the difficulty radio */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x5462b0: dialog 0 */
};
}

void CC_CDECL S4R_CStateMDCampaigns_InitButtons();

bool CC_THISCALL S4R_CStateMDCampaigns_Run(::game::states::addons::CStateMDCampaigns *self);
bool CC_THISCALL S4R_CStateMDCampaigns_HandleEvent(::game::states::addons::CStateMDCampaigns *self, const engine::CEvn_Event *ev);
::game::states::addons::CStateMDCampaigns *CC_THISCALL S4R_CStateMDCampaigns_ctor(::game::states::addons::CStateMDCampaigns *self, int unused);
::game::states::addons::CStateMDCampaigns *CC_THISCALL S4R_CStateMDCampaigns_DeletingDtor(::game::states::addons::CStateMDCampaigns *self, int flags);
void CC_THISCALL S4R_CStateMDCampaigns_dtor(::game::states::addons::CStateMDCampaigns *self);
void CC_THISCALL S4R_CStateMDCampaigns_Open(::game::states::addons::CStateMDCampaigns *self);

#endif
