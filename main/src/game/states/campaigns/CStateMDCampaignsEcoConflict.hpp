/* game/states/campaigns/CStateMDCampaignsEcoConflict.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEMDCAMPAIGNSECOCONFLICT_HPP
#define S4R_CSTATEMDCAMPAIGNSECOCONFLICT_HPP

#include <stddef.h>
#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The Mission CD's Eco and Conflict campaigns screen (factory 0x4DA2F0 = the state, vtable 0x5D9F4C, 4 bytes): dialog 4 of
 * the Mission CD start screens (procedure 0x5468B0). Its buttons send 0x1B66 (campaign 8, wParam = mission 0..2) and
 * 0x1B67 (campaign 9, wParam = mission 0..2); Esc and the back button send 0x1B68 (back to the campaigns menu). */
namespace game::states::addons {
class CStateMDCampaignsEcoConflict : public CGameState {
public:

    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B884A)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B8844)); }
    static int &ProgressA() { return GAME_VAR(int, EXE_ADDRESS(0x007B4514)); } /* GetCampaignProgress(8) when the screen opens */
    static int &ProgressB() { return GAME_VAR(int, EXE_ADDRESS(0x007B4518)); } /* GetCampaignProgress(9) */

    explicit CStateMDCampaignsEcoConflict(int unused);       /* 0x4da350 (the factory passes one unused int) */
    ~CStateMDCampaignsEcoConflict() override;                /* 0x4da410 (deleting: 0x4da3f0) */
    bool Run() override;                                     /* 0x4da640 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4da460 */
    void Open();                                             /* 0x4da6b0: OpenDialog(4, DialogProc) */
    static CGameState *CC_CDECL Create(int unused);          /* 0x4da2f0 */
    static void InitButtons();                               /* 0x546740: the texts and the enabled mission buttons */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x5468b0: dialog 4 */
};
static_assert(sizeof(CStateMDCampaignsEcoConflict) == 4, "CStateMDCampaignsEcoConflict is the 4-byte object of the factory");
}

bool CC_THISCALL S4R_CStateMDCampaignsEcoConflict_Run(::game::states::addons::CStateMDCampaignsEcoConflict *self);
bool CC_THISCALL S4R_CStateMDCampaignsEcoConflict_HandleEvent(::game::states::addons::CStateMDCampaignsEcoConflict *self, const engine::CEvn_Event *ev);
::game::states::addons::CStateMDCampaignsEcoConflict *CC_THISCALL S4R_CStateMDCampaignsEcoConflict_ctor(::game::states::addons::CStateMDCampaignsEcoConflict *self, int unused);
::game::states::addons::CStateMDCampaignsEcoConflict *CC_THISCALL S4R_CStateMDCampaignsEcoConflict_DeletingDtor(::game::states::addons::CStateMDCampaignsEcoConflict *self, int flags);
void CC_THISCALL S4R_CStateMDCampaignsEcoConflict_dtor(::game::states::addons::CStateMDCampaignsEcoConflict *self);
void CC_THISCALL S4R_CStateMDCampaignsEcoConflict_Open(::game::states::addons::CStateMDCampaignsEcoConflict *self);
void CC_CDECL S4R_CStateMDCampaignsEcoConflict_InitButtons();

#endif
