/* game/states/campaigns/CStateAOCampaignViking.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEAOCAMPAIGNVIKING_HPP
#define S4R_CSTATEAOCAMPAIGNVIKING_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"
#include "game/CTextScroller.hpp"

/* The Add-On's Viking campaign screen (factory 0x4C02D0, vtable 0x5D888C, 4 bytes): dialog 2 of the add-on start screens
 * (procedure 0x5321E0 original). Its mission buttons 0x70..0x73 start the briefings of missions 0..3 (command 0x1F4D),
 * the back button 0x6F and Esc send 0x1F4E (back to the Add-On campaigns menu). */
namespace game::states::addons {
class CStateAOCampaignViking : public CGameState {
public:

    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B43C0)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B43BC)); }
    static int &Progress() { return GAME_VAR(int, EXE_ADDRESS(0x007B4524)); } /* GetCampaignProgress(AOVIKING_CAMPAIGN) when the screen opens */

    explicit CStateAOCampaignViking(int unused);              /* 0x4c0330 (the factory passes one unused int) */
    ~CStateAOCampaignViking() override;                       /* 0x4c03e0 (deleting: 0x4c03c0) */
    bool Run() override;                                      /* 0x4c0590 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4c0430 */
    void Open();                                              /* 0x4c0600: OpenDialog(2, DialogProc) */
    static void CC_CDECL InitTexts();                         /* 0x532100: the title, the mission texts, the buttons */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x5321e0: dialog 2 */
    static CGameState *CC_CDECL Create(int unused);           /* 0x4c02d0 */
    /* 0x5325B0 (cdecl, no arguments; ret; eax = the scroller): Init of the scroller at 0xA09D30 (a second CTextScroller, unnamed)
       with the wrap controls 0x81 and 0x7C... (guess of the owner: this state's screens; the caller is not known yet). */
    static ::game::CTextScroller *CC_CDECL InitScroller();
};
static_assert(sizeof(CStateAOCampaignViking) == 4, "CStateAOCampaignViking is the 4-byte object of the factory");
}

bool CC_THISCALL S4R_CStateAOCampaignViking_Run(::game::states::addons::CStateAOCampaignViking *self);
bool CC_THISCALL S4R_CStateAOCampaignViking_HandleEvent(::game::states::addons::CStateAOCampaignViking *self, const engine::CEvn_Event *ev);
::game::states::addons::CStateAOCampaignViking *CC_THISCALL S4R_CStateAOCampaignViking_ctor(::game::states::addons::CStateAOCampaignViking *self, int unused);
::game::states::addons::CStateAOCampaignViking *CC_THISCALL S4R_CStateAOCampaignViking_DeletingDtor(::game::states::addons::CStateAOCampaignViking *self, int flags);
void CC_THISCALL S4R_CStateAOCampaignViking_dtor(::game::states::addons::CStateAOCampaignViking *self);
::game::CTextScroller *CC_CDECL S4R_CStateAOCampaignViking_InitScroller(); /* 0x5325B0 (cdecl, ret; eax = scroller) */
void CC_THISCALL S4R_CStateAOCampaignViking_Open(::game::states::addons::CStateAOCampaignViking *self);
void CC_CDECL S4R_CStateAOCampaignViking_InitTexts();

#endif
