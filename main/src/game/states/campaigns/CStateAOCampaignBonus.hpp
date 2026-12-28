/* game/states/campaigns/CStateAOCampaignBonus.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEAOCAMPAIGNBONUS_HPP
#define S4R_CSTATEAOCAMPAIGNBONUS_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The Add-On's bonus campaign screen (factory 0x4BE8E0, vtable 0x5D8334, 4 bytes): dialog 6 of the add-on start screens
 * (procedure 0x5300B0 original). Its button 0x17 starts the briefing of mission 1 (command 0x1F53), the back button
 * 0x18 returns to the Add-On campaigns menu (command 0x1F54). */
namespace game::states::addons {
class CStateAOCampaignBonus : public CGameState {
public:

    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B4388)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B4384)); }
    static int &Progress() { return GAME_VAR(int, EXE_ADDRESS(0x007B4534)); } /* GetCampaignProgress(AOBONUS_CAMPAIGN) when the screen opens */

    explicit CStateAOCampaignBonus(int unused);               /* 0x4be940 (the factory passes one unused int) */
    ~CStateAOCampaignBonus() override;                        /* 0x4be9f0 (deleting: 0x4be9d0) */
    bool Run() override;                                      /* 0x4beba0 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4bea40 */
    void Open();                                              /* 0x4bec10: OpenDialog(6, DialogProc) */
    static void CC_CDECL InitTexts();                         /* 0x530060: the title and the button text */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x5300b0: dialog 6 */
    static CGameState *CC_CDECL Create(int unused);           /* 0x4be8e0 */
};
static_assert(sizeof(CStateAOCampaignBonus) == 4, "CStateAOCampaignBonus is the 4-byte object of the factory");
}

bool CC_THISCALL S4R_CStateAOCampaignBonus_Run(::game::states::addons::CStateAOCampaignBonus *self);
bool CC_THISCALL S4R_CStateAOCampaignBonus_HandleEvent(::game::states::addons::CStateAOCampaignBonus *self, const engine::CEvn_Event *ev);
::game::states::addons::CStateAOCampaignBonus *CC_THISCALL S4R_CStateAOCampaignBonus_ctor(::game::states::addons::CStateAOCampaignBonus *self, int unused);
::game::states::addons::CStateAOCampaignBonus *CC_THISCALL S4R_CStateAOCampaignBonus_DeletingDtor(::game::states::addons::CStateAOCampaignBonus *self, int flags);
void CC_THISCALL S4R_CStateAOCampaignBonus_dtor(::game::states::addons::CStateAOCampaignBonus *self);
void CC_THISCALL S4R_CStateAOCampaignBonus_Open(::game::states::addons::CStateAOCampaignBonus *self);
void CC_CDECL S4R_CStateAOCampaignBonus_InitTexts();

#endif
