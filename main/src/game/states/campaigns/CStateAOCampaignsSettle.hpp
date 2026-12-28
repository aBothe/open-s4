/* game/states/campaigns/CStateAOCampaignsSettle.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEAOCAMPAIGNSSETTLE_HPP
#define S4R_CSTATEAOCAMPAIGNSSETTLE_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The Add-On's Settle campaign screen (factory 0x4BFA40, vtable 0x5D86C4, 4 bytes): dialog 4 of the add-on start screens
 * (procedure 0x531360 original). Its mission buttons 0x4D..0x50 start the briefings of missions 0..3 (command 0x1F47),
 * the back button 0x51 sends 0x1F52 (Esc sends it too): back to the Add-On campaigns menu. */
namespace game::states::addons {
class CStateAOCampaignsSettle : public CGameState {
public:

    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B43AE)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B43A8)); }
    static int &Progress() { return GAME_VAR(int, EXE_ADDRESS(0x007B452C)); } /* GetCampaignProgress(AOSETTLE_CAMPAIGN) when the screen opens */

    explicit CStateAOCampaignsSettle(int unused);             /* 0x4bfaa0 (the factory passes one unused int) */
    ~CStateAOCampaignsSettle() override;                      /* 0x4bfb50 (deleting: 0x4bfb30) */
    bool Run() override;                                      /* 0x4bfd00 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4bfba0 */
    void Open();                                              /* 0x4bfd70: OpenDialog(4, DialogProc) */
    static void CC_CDECL InitTexts();                         /* 0x531280: the title, the mission texts, the buttons */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x531360: dialog 4 */
    static CGameState *CC_CDECL Create(int unused);           /* 0x4bfa40 */
};
static_assert(sizeof(CStateAOCampaignsSettle) == 4, "CStateAOCampaignsSettle is the 4-byte object of the factory");
}

bool CC_THISCALL S4R_CStateAOCampaignsSettle_Run(::game::states::addons::CStateAOCampaignsSettle *self);
bool CC_THISCALL S4R_CStateAOCampaignsSettle_HandleEvent(::game::states::addons::CStateAOCampaignsSettle *self, const engine::CEvn_Event *ev);
::game::states::addons::CStateAOCampaignsSettle *CC_THISCALL S4R_CStateAOCampaignsSettle_ctor(::game::states::addons::CStateAOCampaignsSettle *self, int unused);
::game::states::addons::CStateAOCampaignsSettle *CC_THISCALL S4R_CStateAOCampaignsSettle_DeletingDtor(::game::states::addons::CStateAOCampaignsSettle *self, int flags);
void CC_THISCALL S4R_CStateAOCampaignsSettle_dtor(::game::states::addons::CStateAOCampaignsSettle *self);
void CC_THISCALL S4R_CStateAOCampaignsSettle_Open(::game::states::addons::CStateAOCampaignsSettle *self);
void CC_CDECL S4R_CStateAOCampaignsSettle_InitTexts();

#endif
