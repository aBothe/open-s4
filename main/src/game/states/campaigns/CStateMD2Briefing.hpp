/* game/states/campaigns/CStateMD2Briefing.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEMD2BRIEFING_HPP
#define S4R_CSTATEMD2BRIEFING_HPP

#include <stddef.h>
#include "msvc6.h"
#include "game/states/CGameState.hpp"
#include "game/CTextScroller.hpp"

/* The briefing of a Mission CD 2 campaign mission (campaigns 0x11..0x14: roman, viking, maya, trojan). Factory 0x4D6210 (state
 * factory, param = mission << 16 | campaign), 0x10 bytes, vtable 0x5D99F4. The screens are the Mission CD 2's dialog 1
 * (procedure 0x543DB0). Its states come from CStateMD2Campaigns (the back and mission events push this state). */
namespace game::states::addons {
class CStateMD2Briefing : public CGameState {
public:

    static msvc6::MsvcString * MapFormat() { return reinterpret_cast<msvc6::MsvcString *>(EXE_ADDRESS(0x007B8770)); } /* the four map file formats, filled by the original's static init */
    static const int * BriefingImages() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FF09C)); } /* [5 * (campaign - 0x11) + mission] */


    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B8760)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B8764)); }

    /* the scrolling text of the dialog: the object at 0x00A161C8 */
    static ::game::CTextScroller &Scroller() { return *reinterpret_cast<::game::CTextScroller *>(EXE_ADDRESS(0x00A161C8)); }
    explicit CStateMD2Briefing(int param);                   /* 0x4d6400: param = mission << 16 | campaign */
    ~CStateMD2Briefing() override;                           /* 0x4d67d0 (deleting: 0x4d67b0) */
    bool Run() override;                                     /* 0x4d7010 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4d6820 */
    void Open();                                             /* 0x4d7080 */
    static CGameState *CC_CDECL Create(int param);           /* 0x4d6210 */
    static void CC_CDECL SetTexts(int campaign, int mission); /* 0x4d71f0 */
    static void CC_CDECL InitDialog();                       /* 0x543ca0: the dialog's open handler */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x543db0: dialog 1 */
    /* 0x543c60 (cdecl, no arguments; ret 0): Init of the scroller (0xA161C8) with wrapDlg 1, wrapCtrl 0x713, dlg 1, ctrl 0x70D, visible 7 */
    static void CC_CDECL InitScroller();
    /* 0x542fb0 (cdecl, one argument n; ret 0; guess: the class is not proven, the job is a table): the text id of the
       entry n = 1..42 (table of 42 ids, 0x116..0x14B); any other n gives 0x13A. */
    static int32_t CC_CDECL TextIdOf(int32_t n);

    int     m_campaign;     /* +4: 0x11..0x14 for the Mission CD 2 campaigns; the campaign of the param's low word */
    int     m_mission;      /* +8: 0-based */
    uint8_t m_previewShown; /* +0xc: cleared by the close event 0x78 */
};
static_assert(offsetof(CStateMD2Briefing, m_campaign) == 0x4, "CStateMD2Briefing::m_campaign at +4");
static_assert(offsetof(CStateMD2Briefing, m_mission) == 0x8, "CStateMD2Briefing::m_mission at +8");
static_assert(offsetof(CStateMD2Briefing, m_previewShown) == 0xC, "CStateMD2Briefing::m_previewShown at +0xC");
static_assert(sizeof(CStateMD2Briefing) == 0x10, "CStateMD2Briefing is the 0x10-byte object of the factory");
}

::game::states::addons::CStateMD2Briefing *CC_THISCALL S4R_CStateMD2Briefing_ctor(::game::states::addons::CStateMD2Briefing *self, int param);
::game::states::addons::CStateMD2Briefing *CC_THISCALL S4R_CStateMD2Briefing_DeletingDtor(::game::states::addons::CStateMD2Briefing *self, int flags);
void CC_THISCALL S4R_CStateMD2Briefing_dtor(::game::states::addons::CStateMD2Briefing *self);
bool CC_THISCALL S4R_CStateMD2Briefing_Run(::game::states::addons::CStateMD2Briefing *self);
bool CC_THISCALL S4R_CStateMD2Briefing_HandleEvent(::game::states::addons::CStateMD2Briefing *self, const engine::CEvn_Event *ev);
void CC_THISCALL S4R_CStateMD2Briefing_Open(::game::states::addons::CStateMD2Briefing *self);
void CC_CDECL S4R_CStateMD2Briefing_InitScroller(); /* 0x543C60 */
int32_t CC_CDECL S4R_CStateMD2Briefing_TextIdOf(int32_t n); /* 0x542FB0 */

#endif
