/* game/states/campaigns/CStateMD2Campaigns.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEMD2CAMPAIGNS_HPP
#define S4R_CSTATEMD2CAMPAIGNS_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The Mission CD 2 campaigns menu ("Die Neue Welt"): factory 0x4D77F0 (the state, 4 bytes, vtable 0x5D9AD8). Its start screen is
 * dialog 0 of the Mission CD 2 (::addons::CMissionCD2, procedure 0x544550). The campaigns are 0x11..0x14, the missions are
 * 0x23xx events; the back command goes to the main menu. */
namespace game::states::addons {
class CStateMD2Campaigns : public CGameState {
public:

    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B87B0)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B87B4)); }
    static int &ProgressCamp11() { return GAME_VAR(int, EXE_ADDRESS(0x007B4538)); } /* GetCampaignProgress(0x11) (A) */
    static int &ProgressCamp13() { return GAME_VAR(int, EXE_ADDRESS(0x007B4540)); } /* GetCampaignProgress(0x13) (B) */
    static int &ProgressCamp12() { return GAME_VAR(int, EXE_ADDRESS(0x007B453C)); } /* GetCampaignProgress(0x12) (C) */
    static int &ProgressCamp14() { return GAME_VAR(int, EXE_ADDRESS(0x007B4544)); } /* GetCampaignProgress(0x14) (D) */

    explicit CStateMD2Campaigns(int unused);                 /* 0x4d7850 */
    ~CStateMD2Campaigns() override;                          /* 0x4d7930 (deleting: 0x4d7910) */
    bool Run() override;                                     /* 0x4d7c20 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4d7980 */
    void Open();                                             /* 0x4d7c90 */
    static CGameState *CC_CDECL Create(int unused);          /* 0x4d77f0 (the factory with the SEH frame) */
    static void InitButtons();                               /* 0x544190: the progress visibility and the difficulty radio */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x544550: dialog 0 */
};
static_assert(sizeof(CStateMD2Campaigns) == 4, "CStateMD2Campaigns is the 4-byte object of the factory");
}

void CC_CDECL S4R_CStateMD2Campaigns_InitButtons();
bool CC_THISCALL S4R_CStateMD2Campaigns_Run(::game::states::addons::CStateMD2Campaigns *self);
bool CC_THISCALL S4R_CStateMD2Campaigns_HandleEvent(::game::states::addons::CStateMD2Campaigns *self, const engine::CEvn_Event *ev);
::game::states::addons::CStateMD2Campaigns *CC_THISCALL S4R_CStateMD2Campaigns_ctor(::game::states::addons::CStateMD2Campaigns *self, int unused);
::game::states::addons::CStateMD2Campaigns *CC_THISCALL S4R_CStateMD2Campaigns_DeletingDtor(::game::states::addons::CStateMD2Campaigns *self, int flags);
void CC_THISCALL S4R_CStateMD2Campaigns_dtor(::game::states::addons::CStateMD2Campaigns *self);
void CC_THISCALL S4R_CStateMD2Campaigns_Open(::game::states::addons::CStateMD2Campaigns *self);

#endif
