/* game/states/campaigns/CStateCampaignDark.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATECAMPAIGNDARK_HPP
#define S4R_CSTATECAMPAIGNDARK_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The Dark Tribe campaign menu (factory 0x4C2DF0 = STATE_CAMPAIGN_DARK, vtable 0x5D8C1C, 4 bytes): dialog 9 of the
 * start screens (procedure 0x535270 original). A campaign choice pushes the intro videos (when ShowVideos is on),
 * the briefing of the chosen mission, or the single player type menu. */
namespace game::states::campaigns {
class CStateCampaignDark : public CGameState {
public:

    static int &Progress() { return GAME_VAR(int, 0x007B4504); } /* GetCampaignProgress(4) when the menu opens */
    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, 0x007B4560); }
    static DWORD &LastRender() { return GAME_VAR(DWORD, 0x007B4564); }

    explicit CStateCampaignDark(int unused);          /* 0x4c2e50 */
    ~CStateCampaignDark() override;                   /* 0x4c2ed0 (deleting: 0x4c2eb0) */
    bool Run() override;                              /* 0x4c3160 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4c2f20 */
    void Open();                                      /* 0x4c31d0 */
    static CGameState *CC_CDECL Create(int unused);   /* 0x4c2df0 */
};
}

bool CC_THISCALL S4R_CStateCampaignDark_Run(::game::states::campaigns::CStateCampaignDark *self);
bool CC_THISCALL S4R_CStateCampaignDark_HandleEvent(::game::states::campaigns::CStateCampaignDark *self, const engine::CEvn_Event *ev);
::game::states::campaigns::CStateCampaignDark *CC_THISCALL S4R_CStateCampaignDark_ctor(::game::states::campaigns::CStateCampaignDark *self, int unused);
::game::states::campaigns::CStateCampaignDark *CC_THISCALL S4R_CStateCampaignDark_DeletingDtor(::game::states::campaigns::CStateCampaignDark *self, int flags);
void CC_THISCALL S4R_CStateCampaignDark_dtor(::game::states::campaigns::CStateCampaignDark *self);
void CC_THISCALL S4R_CStateCampaignDark_Open(::game::states::campaigns::CStateCampaignDark *self);

#endif