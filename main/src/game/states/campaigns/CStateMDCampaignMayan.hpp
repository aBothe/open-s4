/* game/states/campaigns/CStateMDCampaignMayan.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEMDCAMPAIGNMAYAN_HPP
#define S4R_CSTATEMDCAMPAIGNMAYAN_HPP

#include <stddef.h>
#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The Mission CD's Mayan campaign screen (factory 0x4D9610 = the state, vtable 0x5D9CA0, 4 bytes): dialog 2 of the Mission
 * CD start screens (procedure 0x5457F0). Its mission buttons send 0x1B62 (wParam = mission 0..4), Esc and the back button
 * send 0x1B63 (back to the campaigns menu, CStateMDCampaigns). */
namespace game::states::addons {
class CStateMDCampaignMayan : public CGameState {
public:

    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B8832)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B882C)); }
    static int &Progress() { return GAME_VAR(int, EXE_ADDRESS(0x007B4510)); } /* GetCampaignProgress(7) when the screen opens */

    explicit CStateMDCampaignMayan(int unused);              /* 0x4d9670 (the factory passes one unused int) */
    ~CStateMDCampaignMayan() override;                       /* 0x4d9720 (deleting: 0x4d9700) */
    bool Run() override;                                     /* 0x4d98d0 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4d9770 */
    void Open();                                             /* 0x4d9940: OpenDialog(2, DialogProc) */
    static CGameState *CC_CDECL Create(int unused);          /* 0x4d9610 */
    static void InitButtons();                               /* 0x5456b0: the texts and the enabled mission buttons */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x5457f0: dialog 2 */
};
static_assert(sizeof(CStateMDCampaignMayan) == 4, "CStateMDCampaignMayan is the 4-byte object of the factory");
}

bool CC_THISCALL S4R_CStateMDCampaignMayan_Run(::game::states::addons::CStateMDCampaignMayan *self);
bool CC_THISCALL S4R_CStateMDCampaignMayan_HandleEvent(::game::states::addons::CStateMDCampaignMayan *self, const engine::CEvn_Event *ev);
::game::states::addons::CStateMDCampaignMayan *CC_THISCALL S4R_CStateMDCampaignMayan_ctor(::game::states::addons::CStateMDCampaignMayan *self, int unused);
::game::states::addons::CStateMDCampaignMayan *CC_THISCALL S4R_CStateMDCampaignMayan_DeletingDtor(::game::states::addons::CStateMDCampaignMayan *self, int flags);
void CC_THISCALL S4R_CStateMDCampaignMayan_dtor(::game::states::addons::CStateMDCampaignMayan *self);
void CC_THISCALL S4R_CStateMDCampaignMayan_Open(::game::states::addons::CStateMDCampaignMayan *self);
void CC_CDECL S4R_CStateMDCampaignMayan_InitButtons();

#endif
