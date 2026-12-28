/* game/states/campaigns/CStateAOBriefing.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEAOBRIEFING_HPP
#define S4R_CSTATEAOBRIEFING_HPP

#include <stddef.h>
#include "msvc6.h"
#include "game/states/CGameState.hpp"
#include "game/CTextScroller.hpp"

/* The briefing of an Add-On campaign mission (factory 0x4BCAD0 = the state factory, param = mission << 16 | campaign,
 * campaigns 0xB..0x10: Roman, Viking, Mayan, Settle, Trojan, Bonus). 0x10 bytes, vtable 0x5D8250. The screen is dialog 7
 * of the add-on start screens (procedure 0x52FC70 original). OK loads the Add-On map and starts the game; Esc and the back
 * button (0x1F55) go back to the campaign screen of the campaign (the table of the original). Its state is the same as
 * CStateBriefing's (the single player briefing), with the Add-On's dialog, map files and campaign numbers. */
namespace game::states::addons {
class CStateAOBriefing : public CGameState {
public:

    static msvc6::MsvcString * SpeechFormat() { return reinterpret_cast<msvc6::MsvcString *>(EXE_ADDRESS(0x007B42C0)); } /* six strings of 0x10 bytes: the speech file of campaign - 0xB */
    static msvc6::MsvcString * MapFormat() { return reinterpret_cast<msvc6::MsvcString *>(EXE_ADDRESS(0x007B4320)); } /* six strings of 0x10 bytes: the map file of campaign - 0xB */
    static const int * Images() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FCD98)); } /* [12 * (campaign - 0xB) + mission] */


    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B42BA)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B4380)); }

    /* the scrolling text of the dialog: the object at 0x00A09518 */
    static ::game::CTextScroller &Scroller() { return *reinterpret_cast<::game::CTextScroller *>(EXE_ADDRESS(0x00A09518)); }
    explicit CStateAOBriefing(int param);                    /* 0x4bcff0: param = mission << 16 | campaign */
    ~CStateAOBriefing() override;                            /* 0x4bd310 (the body; deleting: 0x4bd2f0) */
    bool Run() override;                                     /* 0x4bdc30 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4bd360 */
    void Open();                                             /* 0x4bdca0: S4R_OpenStartScreensWith(7, DialogProc) */
    static CGameState *CC_CDECL Create(int param);           /* 0x4bcad0 */
    static void CC_CDECL SetTexts(int campaign, int mission); /* 0x4be090 */
    static void CC_CDECL InitTexts();                        /* 0x52fb70: the dialog's open handler */
    static void CC_CDECL InitMapFormats();                   /* 0x4bcb40: MapFormat(), called by the static initializer 0x4bcb30 */
    static void CC_CDECL InitSpeechFormats();                /* 0x4bcda0: SpeechFormat(), called by the static initializer 0x4bcd90 */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x52fc70: dialog 7 */

    int     m_campaign;     /* +4: 0xB..0x10 (see SetTexts); the campaign of the param's low word */
    int     m_mission;      /* +8: 0-based */
    uint8_t m_previewShown; /* +0xc: cleared by the close event 0x78 (the original keeps the field) */
};
static_assert(offsetof(CStateAOBriefing, m_campaign) == 0x4, "CStateAOBriefing::m_campaign at +4");
static_assert(offsetof(CStateAOBriefing, m_mission) == 0x8, "CStateAOBriefing::m_mission at +8");
static_assert(offsetof(CStateAOBriefing, m_previewShown) == 0xC, "CStateAOBriefing::m_previewShown at +0xC");
static_assert(sizeof(CStateAOBriefing) == 0x10, "CStateAOBriefing is the 0x10-byte object of the factory");
}

::game::states::addons::CStateAOBriefing *CC_THISCALL S4R_CStateAOBriefing_ctor(::game::states::addons::CStateAOBriefing *self, int param);
::game::states::addons::CStateAOBriefing *CC_THISCALL S4R_CStateAOBriefing_DeletingDtor(::game::states::addons::CStateAOBriefing *self, int flags);
void CC_THISCALL S4R_CStateAOBriefing_dtor(::game::states::addons::CStateAOBriefing *self);
bool CC_THISCALL S4R_CStateAOBriefing_Run(::game::states::addons::CStateAOBriefing *self);
bool CC_THISCALL S4R_CStateAOBriefing_HandleEvent(::game::states::addons::CStateAOBriefing *self, const engine::CEvn_Event *ev);
void CC_THISCALL S4R_CStateAOBriefing_Open(::game::states::addons::CStateAOBriefing *self);
void CC_CDECL S4R_CStateAOBriefing_SetTexts(int campaign, int mission);
void CC_CDECL S4R_CStateAOBriefing_InitTexts();

#endif
