/* game/states/campaigns/CStateXMD3Briefing.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEXMD3BRIEFING_HPP
#define S4R_CSTATEXMD3BRIEFING_HPP

#include <stddef.h>
#include "msvc6.h"
#include "game/states/CGameState.hpp"
#include "game/CTextScroller.hpp"

/* The briefing of a Mission CD 3 campaign mission (campaigns 0x15..0x18). Factory 0x4DE3A0 (state factory, param = mission << 16 |
 * campaign), 0x10 bytes, vtable 0x5DA740. The screens are the Mission CD 3's dialog 1 (procedure 0x549870). Its states come from
 * CStateXMD3Campaigns (factory 0x4DF860, the back event pushes it). */
namespace game::states::addons {
class CStateXMD3Briefing : public CGameState {
public:

    static msvc6::MsvcString * MapFormat() { return reinterpret_cast<msvc6::MsvcString *>(EXE_ADDRESS(0x007B8968)); } /* four map file formats (filled by the original's static init) */


    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B8964)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B8960)); }

    /* the scrolling text of the dialog: the object at 0x00A172A0 */
    static ::game::CTextScroller &Scroller() { return *reinterpret_cast<::game::CTextScroller *>(EXE_ADDRESS(0x00A172A0)); }
    explicit CStateXMD3Briefing(int param);                  /* 0x4de590: param = mission << 16 | campaign */
    ~CStateXMD3Briefing() override;                          /* 0x4de9d0 (deleting: 0x4de9b0) */
    bool Run() override;                                     /* 0x4defc0 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4dea20 */
    /* 0x4DF030 (stdcall, one argument: show; ret 4): shows or hides the preview image 0xB6E of dialog 1; a static member, it reads
     * no field of the object. The render is CStateMDRandomMapParameters::RenderPreview (0x4CF690). */
    static void ShowPreview(bool show);
    void Open();                                             /* 0x4df0f0 */
    static CGameState *CC_CDECL Create(int param);           /* 0x4de3a0 */
    static void CC_CDECL SetTexts(int campaign, int mission); /* 0x4df260 */
    static void CC_CDECL InitDialog();                       /* 0x549790: the dialog's open handler */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x549870: dialog 1 */
    /* 0x549750 (cdecl, no arguments; ret 0): Init of the scroller (0xA172A0) with wrapDlg 1, wrapCtrl 0xB6B, dlg 1, ctrl 0xB65, visible 7 */
    static void CC_CDECL InitScroller();

    int     m_campaign;     /* +4: 0x15..0x18 for the Mission CD 3 campaigns; the campaign of the param's low word */
    int     m_mission;      /* +8: 0-based */
    uint8_t m_previewShown; /* +0xc: cleared by the close event 0x78 */
};
static_assert(offsetof(CStateXMD3Briefing, m_campaign) == 0x4, "CStateXMD3Briefing::m_campaign at +4");
static_assert(offsetof(CStateXMD3Briefing, m_mission) == 0x8, "CStateXMD3Briefing::m_mission at +8");
static_assert(offsetof(CStateXMD3Briefing, m_previewShown) == 0xC, "CStateXMD3Briefing::m_previewShown at +0xC");
static_assert(sizeof(CStateXMD3Briefing) == 0x10, "CStateXMD3Briefing is the 0x10-byte object of the factory");
}

::game::states::addons::CStateXMD3Briefing *CC_THISCALL S4R_CStateXMD3Briefing_ctor(::game::states::addons::CStateXMD3Briefing *self, int param);
::game::states::addons::CStateXMD3Briefing *CC_THISCALL S4R_CStateXMD3Briefing_DeletingDtor(::game::states::addons::CStateXMD3Briefing *self, int flags);
void CC_THISCALL S4R_CStateXMD3Briefing_dtor(::game::states::addons::CStateXMD3Briefing *self);
bool CC_THISCALL S4R_CStateXMD3Briefing_Run(::game::states::addons::CStateXMD3Briefing *self);
bool CC_THISCALL S4R_CStateXMD3Briefing_HandleEvent(::game::states::addons::CStateXMD3Briefing *self, const engine::CEvn_Event *ev);
void CC_THISCALL S4R_CStateXMD3Briefing_Open(::game::states::addons::CStateXMD3Briefing *self);
void CC_STDCALL S4R_CStateXMD3Briefing_ShowPreview(uint8_t show); /* 0x4DF030 */
void CC_CDECL S4R_CStateXMD3Briefing_InitScroller(); /* 0x549750 */

#endif
