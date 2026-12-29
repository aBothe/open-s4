/* game/states/campaigns/CStateCampaignDark.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATECAMPAIGNDARK_HPP
#define S4R_CSTATECAMPAIGNDARK_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The Dark Tribe campaign menu (factory 0x4C2DF0 = STATE_CAMPAIGN_DARK, vtable 0x5D8C1C, 4 bytes): dialog 9 of the
 * start screens (procedure 0x535270 original). A campaign choice pushes the intro videos (when ShowVideos is on),
 * the briefing of the chosen mission, or the single player type menu. */
namespace game::states::campaigns {
class CStateCampaignDark final : public CGameState {
public:

    static int &Progress() { static int value{}; return value; } /* 0x7B4504: GetCampaignProgress(4) when the menu opens */
    static uint8_t &RenderInit() { static uint8_t value{}; return value; } /* 0x7B4560 */
    static DWORD &LastRender() { static DWORD value{}; return value; } /* 0x7B4564 */

    explicit CStateCampaignDark(int unused);          /* 0x4c2e50 */
    ~CStateCampaignDark() override;                   /* 0x4c2ed0 (deleting: 0x4c2eb0) */
    bool Run() override;                              /* 0x4c3160 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4c2f20 */
    void Open();                                      /* 0x4c31d0 */
    static CGameState *CC_CDECL Create(int unused);   /* 0x4c2df0 */
    /* 0x534FB0 (cdecl, no arguments; ret 0): the texts of dialog 9 (0x8D8 on control 0x81F, 0x318..0x31F on 0x821..0x826, 0xE9B..0xEA0
     * on 0x827..0x82C), then the controls from 0x822 + Progress() to 0x82C are disabled when Progress() is 0..10 (unsigned compare). Called
     * by the dialog procedure 0x535270 (still original). Nothing when the text manager does not exist (0xA32A3C). */
    static void CC_CDECL RefreshTexts();
};
}

bool CC_THISCALL S4R_CStateCampaignDark_Run(::game::states::campaigns::CStateCampaignDark *self);
bool CC_THISCALL S4R_CStateCampaignDark_HandleEvent(::game::states::campaigns::CStateCampaignDark *self, const engine::CEvn_Event *ev);
::game::states::campaigns::CStateCampaignDark *CC_THISCALL S4R_CStateCampaignDark_ctor(::game::states::campaigns::CStateCampaignDark *self, int unused);
::game::states::campaigns::CStateCampaignDark *CC_THISCALL S4R_CStateCampaignDark_DeletingDtor(::game::states::campaigns::CStateCampaignDark *self, int flags);
void CC_THISCALL S4R_CStateCampaignDark_dtor(::game::states::campaigns::CStateCampaignDark *self);
void CC_THISCALL S4R_CStateCampaignDark_Open(::game::states::campaigns::CStateCampaignDark *self);
void CC_CDECL S4R_CStateCampaignDark_RefreshTexts(void);
bool CC_CDECL S4R_CStateCampaignDark_DialogProc(int event, int ctrl, int param); /* 0x535270: GuiDialogProc of dialog 9 */

#endif