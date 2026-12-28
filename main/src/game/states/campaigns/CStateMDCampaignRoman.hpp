/* game/states/campaigns/CStateMDCampaignRoman.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEMDCAMPAIGNROMAN_HPP
#define S4R_CSTATEMDCAMPAIGNROMAN_HPP

#include <stddef.h>
#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The Mission CD's Roman campaign screen (factory 0x4D99E0 = the state, vtable 0x5D9D84, 4 bytes): dialog 1 of the Mission
 * CD start screens (procedure 0x545D90). Its mission buttons send 0x1B60 (wParam = mission 0..4), Esc and the back button
 * send 0x1B61 (back to the campaigns menu, CStateMDCampaigns). */
namespace game::states::addons {
class CStateMDCampaignRoman : public CGameState {
public:

    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B8836)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B8838)); }
    static int &Progress() { return GAME_VAR(int, EXE_ADDRESS(0x007B4508)); } /* GetCampaignProgress(5) when the screen opens */

    explicit CStateMDCampaignRoman(int unused);              /* 0x4d9a40 (the factory passes one unused int) */
    ~CStateMDCampaignRoman() override;                       /* 0x4d9af0 (deleting: 0x4d9ad0) */
    bool Run() override;                                     /* 0x4d9ca0 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4d9b40 */
    void Open();                                             /* 0x4d9d10: OpenDialog(1, DialogProc) */
    static CGameState *CC_CDECL Create(int unused);          /* 0x4d99e0 */
    static void InitButtons();                               /* 0x545c50: the texts and the enabled mission buttons */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x545d90: dialog 1 */
};
static_assert(sizeof(CStateMDCampaignRoman) == 4, "CStateMDCampaignRoman is the 4-byte object of the factory");
}

bool CC_THISCALL S4R_CStateMDCampaignRoman_Run(::game::states::addons::CStateMDCampaignRoman *self);
bool CC_THISCALL S4R_CStateMDCampaignRoman_HandleEvent(::game::states::addons::CStateMDCampaignRoman *self, const engine::CEvn_Event *ev);
::game::states::addons::CStateMDCampaignRoman *CC_THISCALL S4R_CStateMDCampaignRoman_ctor(::game::states::addons::CStateMDCampaignRoman *self, int unused);
::game::states::addons::CStateMDCampaignRoman *CC_THISCALL S4R_CStateMDCampaignRoman_DeletingDtor(::game::states::addons::CStateMDCampaignRoman *self, int flags);
void CC_THISCALL S4R_CStateMDCampaignRoman_dtor(::game::states::addons::CStateMDCampaignRoman *self);
void CC_THISCALL S4R_CStateMDCampaignRoman_Open(::game::states::addons::CStateMDCampaignRoman *self);
void CC_CDECL S4R_CStateMDCampaignRoman_InitButtons();

#endif
