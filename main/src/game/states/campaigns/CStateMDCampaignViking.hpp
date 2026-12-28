/* game/states/campaigns/CStateMDCampaignViking.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEMDCAMPAIGNVIKING_HPP
#define S4R_CSTATEMDCAMPAIGNVIKING_HPP

#include <stddef.h>
#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The Mission CD's Viking campaign screen (factory 0x4DA750 = the state, vtable 0x5DA030, 4 bytes): dialog 3 of the Mission
 * CD start screens (procedure 0x546EB0). Its mission buttons send 0x1B64 (wParam = mission 0..4), Esc and the back button
 * send 0x1B65 (back to the campaigns menu, CStateMDCampaigns). */
namespace game::states::addons {
class CStateMDCampaignViking : public CGameState {
public:

    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B884C)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B8850)); }
    static int &Progress() { return GAME_VAR(int, EXE_ADDRESS(0x007B450C)); } /* GetCampaignProgress(6) when the screen opens */

    explicit CStateMDCampaignViking(int unused);             /* 0x4da7b0 (the factory passes one unused int) */
    ~CStateMDCampaignViking() override;                      /* 0x4da860 (deleting: 0x4da840) */
    bool Run() override;                                     /* 0x4daa10 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4da8b0 */
    void Open();                                             /* 0x4daa80: OpenDialog(3, DialogProc) */
    static CGameState *CC_CDECL Create(int unused);          /* 0x4da750 */
    static void InitButtons();                               /* 0x546d70: the texts and the enabled mission buttons */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x546eb0: dialog 3 */
};
static_assert(sizeof(CStateMDCampaignViking) == 4, "CStateMDCampaignViking is the 4-byte object of the factory");
}

bool CC_THISCALL S4R_CStateMDCampaignViking_Run(::game::states::addons::CStateMDCampaignViking *self);
bool CC_THISCALL S4R_CStateMDCampaignViking_HandleEvent(::game::states::addons::CStateMDCampaignViking *self, const engine::CEvn_Event *ev);
::game::states::addons::CStateMDCampaignViking *CC_THISCALL S4R_CStateMDCampaignViking_ctor(::game::states::addons::CStateMDCampaignViking *self, int unused);
::game::states::addons::CStateMDCampaignViking *CC_THISCALL S4R_CStateMDCampaignViking_DeletingDtor(::game::states::addons::CStateMDCampaignViking *self, int flags);
void CC_THISCALL S4R_CStateMDCampaignViking_dtor(::game::states::addons::CStateMDCampaignViking *self);
void CC_THISCALL S4R_CStateMDCampaignViking_Open(::game::states::addons::CStateMDCampaignViking *self);
void CC_CDECL S4R_CStateMDCampaignViking_InitButtons();

#endif
