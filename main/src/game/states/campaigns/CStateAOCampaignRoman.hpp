/* game/states/campaigns/CStateAOCampaignRoman.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEAOCAMPAIGNROMAN_HPP
#define S4R_CSTATEAOCAMPAIGNROMAN_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The Add-On's Roman campaign screen (factory 0x4BF080, vtable 0x5D84FC, 4 bytes): dialog 1 of the add-on start screens
 * (procedure 0x530900 original). Its mission buttons 0x2F..0x32 start the briefings of missions 0..3 (command 0x1F49),
 * the back button 0x2E and Esc send 0x1F4A (back to the Add-On campaigns menu). */
namespace game::states::addons {
class CStateAOCampaignRoman : public CGameState {
public:

    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B439A)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B4394)); }
    static int &Progress() { return GAME_VAR(int, EXE_ADDRESS(0x007B4520)); } /* GetCampaignProgress(AOROMAN_CAMPAIGN) when the screen opens */

    explicit CStateAOCampaignRoman(int unused);               /* 0x4bf0e0 (the factory passes one unused int) */
    ~CStateAOCampaignRoman() override;                        /* 0x4bf190 (deleting: 0x4bf170) */
    bool Run() override;                                      /* 0x4bf340 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4bf1e0 */
    void Open();                                              /* 0x4bf3b0: OpenDialog(1, DialogProc) */
    static void CC_CDECL InitTexts();                         /* 0x530820: the title, the mission texts, the buttons */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x530900: dialog 1 */
    static CGameState *CC_CDECL Create(int unused);           /* 0x4bf080 */
};
static_assert(sizeof(CStateAOCampaignRoman) == 4, "CStateAOCampaignRoman is the 4-byte object of the factory");
}

bool CC_THISCALL S4R_CStateAOCampaignRoman_Run(::game::states::addons::CStateAOCampaignRoman *self);
bool CC_THISCALL S4R_CStateAOCampaignRoman_HandleEvent(::game::states::addons::CStateAOCampaignRoman *self, const engine::CEvn_Event *ev);
::game::states::addons::CStateAOCampaignRoman *CC_THISCALL S4R_CStateAOCampaignRoman_ctor(::game::states::addons::CStateAOCampaignRoman *self, int unused);
::game::states::addons::CStateAOCampaignRoman *CC_THISCALL S4R_CStateAOCampaignRoman_DeletingDtor(::game::states::addons::CStateAOCampaignRoman *self, int flags);
void CC_THISCALL S4R_CStateAOCampaignRoman_dtor(::game::states::addons::CStateAOCampaignRoman *self);
void CC_THISCALL S4R_CStateAOCampaignRoman_Open(::game::states::addons::CStateAOCampaignRoman *self);
void CC_CDECL S4R_CStateAOCampaignRoman_InitTexts();

#endif
