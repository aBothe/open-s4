/* game/states/campaigns/CStateAOCampaigns.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEAOCAMPAIGNS_HPP
#define S4R_CSTATEAOCAMPAIGNS_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The Add-On campaigns menu (factory 0x4BF450, vtable 0x5D85E0, 4 bytes): the add-on's main screen (dialog 0 of
 * the add-on start screens, procedure 0x530D60 original), opened over the main menu's screens. Its HandleEvent is
 * still the original code (0x4BF5A0): it starts the add-on campaigns and the add-on's briefings. */
namespace game::states::addons {
class CStateAOCampaigns : public CGameState {
public:

    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B439C)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B43A0)); }

    explicit CStateAOCampaigns(int unused);           /* 0x4bf4b0 */
    ~CStateAOCampaigns() override;                    /* 0x4bf550 (deleting: 0x4bf530) */
    bool Run() override;                              /* 0x4bf8d0 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4bf5a0 */
    void Open();                                      /* 0x4bf940 */
    static CGameState *CC_CDECL Create(int unused);   /* 0x4bf450 */
};
}

bool CC_THISCALL S4R_CStateAOCampaigns_Run(::game::states::addons::CStateAOCampaigns *self);
::game::states::addons::CStateAOCampaigns *CC_THISCALL S4R_CStateAOCampaigns_ctor(::game::states::addons::CStateAOCampaigns *self, int unused);
::game::states::addons::CStateAOCampaigns *CC_THISCALL S4R_CStateAOCampaigns_DeletingDtor(::game::states::addons::CStateAOCampaigns *self, int flags);
void CC_THISCALL S4R_CStateAOCampaigns_dtor(::game::states::addons::CStateAOCampaigns *self);
void CC_THISCALL S4R_CStateAOCampaigns_Open(::game::states::addons::CStateAOCampaigns *self);
bool CC_THISCALL S4R_CStateAOCampaigns_HandleEvent(::game::states::addons::CStateAOCampaigns *self, const engine::CEvn_Event *ev);
bool CC_CDECL S4R_CStateAOCampaigns_DialogProc(int event, int ctrl, int param); /* 0x530D60: GuiDialogProc of dialog 0 */

#endif