/* game/states/campaigns/CStateAOCampaignMayan.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEAOCAMPAIGNMAYAN_HPP
#define S4R_CSTATEAOCAMPAIGNMAYAN_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The Add-On's Mayan campaign screen (factory 0x4BECB0, vtable 0x5D8418, 4 bytes): dialog 3 of the add-on start screens
 * (procedure 0x530460 original). Its mission buttons 0x22..0x25 start the briefings of missions 0..3 (command 0x1F4B),
 * the back button 0x21 and Esc send 0x1F4C (back to the Add-On campaigns menu). */
namespace game::states::addons {
class CStateAOCampaignMayan : public CGameState {
public:

    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B438C)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B4390)); }
    static int &Progress() { return GAME_VAR(int, EXE_ADDRESS(0x007B4528)); } /* GetCampaignProgress(AOMAYAN_CAMPAIGN) when the screen opens */

    explicit CStateAOCampaignMayan(int unused);               /* 0x4bed10 (the factory passes one unused int) */
    ~CStateAOCampaignMayan() override;                        /* 0x4bedc0 (deleting: 0x4beda0) */
    bool Run() override;                                      /* 0x4bef70 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4bee10 */
    void Open();                                              /* 0x4befe0: OpenDialog(3, DialogProc) */
    static void CC_CDECL InitTexts();                         /* 0x530380: the title, the mission texts, the buttons */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x530460: dialog 3 */
    static CGameState *CC_CDECL Create(int unused);           /* 0x4becb0 */
};
static_assert(sizeof(CStateAOCampaignMayan) == 4, "CStateAOCampaignMayan is the 4-byte object of the factory");
}

bool CC_THISCALL S4R_CStateAOCampaignMayan_Run(::game::states::addons::CStateAOCampaignMayan *self);
bool CC_THISCALL S4R_CStateAOCampaignMayan_HandleEvent(::game::states::addons::CStateAOCampaignMayan *self, const engine::CEvn_Event *ev);
::game::states::addons::CStateAOCampaignMayan *CC_THISCALL S4R_CStateAOCampaignMayan_ctor(::game::states::addons::CStateAOCampaignMayan *self, int unused);
::game::states::addons::CStateAOCampaignMayan *CC_THISCALL S4R_CStateAOCampaignMayan_DeletingDtor(::game::states::addons::CStateAOCampaignMayan *self, int flags);
void CC_THISCALL S4R_CStateAOCampaignMayan_dtor(::game::states::addons::CStateAOCampaignMayan *self);
void CC_THISCALL S4R_CStateAOCampaignMayan_Open(::game::states::addons::CStateAOCampaignMayan *self);
void CC_CDECL S4R_CStateAOCampaignMayan_InitTexts();

#endif
