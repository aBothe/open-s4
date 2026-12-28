/* game/states/campaigns/CStateAOCampaignTrojan.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEAOCAMPAIGNTROJAN_HPP
#define S4R_CSTATEAOCAMPAIGNTROJAN_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The Add-On's Trojan campaign screen (factory 0x4BFE10, vtable 0x5D87A8, 4 bytes): dialog 5 of the add-on start screens
 * (procedure 0x531970 original). Its mission buttons 0x5B..0x66 start the briefings of missions 0..11 (command 0x1F4F;
 * mission 0 plays the intro video first when the video setting is on), the back button 0x5A and Esc send 0x1F50 (back
 * to the Add-On campaigns menu). */
namespace game::states::addons {
class CStateAOCampaignTrojan : public CGameState {
public:

    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B43B0)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B43B4)); }
    static int &Progress() { return GAME_VAR(int, EXE_ADDRESS(0x007B4530)); } /* GetCampaignProgress(AOTROJAN_CAMPAIGN) when the screen opens */

    explicit CStateAOCampaignTrojan(int unused);              /* 0x4bfe70 (the factory passes one unused int) */
    ~CStateAOCampaignTrojan() override;                       /* 0x4bff20 (deleting: 0x4bff00) */
    bool Run() override;                                      /* 0x4c0170 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4bff70 */
    void Open();                                              /* 0x4c01e0: OpenDialog(5, DialogProc) */
    static void CC_CDECL InitTexts();                         /* 0x531720: the title, the mission texts, the buttons */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x531970: dialog 5 */
    static CGameState *CC_CDECL Create(int unused);           /* 0x4bfe10 */
};
static_assert(sizeof(CStateAOCampaignTrojan) == 4, "CStateAOCampaignTrojan is the 4-byte object of the factory");
}

bool CC_THISCALL S4R_CStateAOCampaignTrojan_Run(::game::states::addons::CStateAOCampaignTrojan *self);
bool CC_THISCALL S4R_CStateAOCampaignTrojan_HandleEvent(::game::states::addons::CStateAOCampaignTrojan *self, const engine::CEvn_Event *ev);
::game::states::addons::CStateAOCampaignTrojan *CC_THISCALL S4R_CStateAOCampaignTrojan_ctor(::game::states::addons::CStateAOCampaignTrojan *self, int unused);
::game::states::addons::CStateAOCampaignTrojan *CC_THISCALL S4R_CStateAOCampaignTrojan_DeletingDtor(::game::states::addons::CStateAOCampaignTrojan *self, int flags);
void CC_THISCALL S4R_CStateAOCampaignTrojan_dtor(::game::states::addons::CStateAOCampaignTrojan *self);
void CC_THISCALL S4R_CStateAOCampaignTrojan_Open(::game::states::addons::CStateAOCampaignTrojan *self);
void CC_CDECL S4R_CStateAOCampaignTrojan_InitTexts();

#endif
