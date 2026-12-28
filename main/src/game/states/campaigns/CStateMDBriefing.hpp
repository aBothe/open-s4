/* game/states/campaigns/CStateMDBriefing.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEMDBRIEFING_HPP
#define S4R_CSTATEMDBRIEFING_HPP

#include <stddef.h>
#include "msvc6.h"
#include "game/states/CGameState.hpp"
#include "game/CTextScroller.hpp"

/* The briefing of a Mission CD campaign mission (campaigns 5..10: Romans, Vikings, Mayas, Settlers, Conflict, Bonus).
 * Factory 0x4D7D30 (state factory, param = mission << 16 | campaign), 0x10 bytes, vtable 0x5D9BBC. The screens are the
 * Mission CD's dialog 5 (procedure 0x5452D0). Its states come from CStateMDCampaigns (the campaign states push it) and
 * the mission OK starts the map through the Mission CD's map files. */
namespace game::states::addons {
class CStateMDBriefing : public CGameState {
public:

    static msvc6::MsvcString * MapFormat() { return reinterpret_cast<msvc6::MsvcString *>(EXE_ADDRESS(0x007B87C8)); } /* six strings of 0x10 bytes: the map file formats */
    static const int * BriefingImages() { return reinterpret_cast<const int *>(EXE_ADDRESS(0x005FF294)); } /* [5 * (campaign - 5) + mission] */


    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B87C4)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B87C0)); }

    /* the scrolling text of the dialog: the object at 0x00A169C8 */
    static ::game::CTextScroller &Scroller() { return *reinterpret_cast<::game::CTextScroller *>(EXE_ADDRESS(0x00A169C8)); }
    explicit CStateMDBriefing(int param);                    /* 0x4d7ff0: param = mission << 16 | campaign */
    ~CStateMDBriefing() override;                            /* 0x4d83e0 (deleting: 0x4d83c0) */
    bool Run() override;                                     /* 0x4d8b90 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4d8430 */
    void Open();                                             /* 0x4d8c00 */
    bool CreateGui(void *guiSet);                            /* 0x4d8c20 (not referenced by the original) */
    static CGameState *CC_CDECL Create(int param);           /* 0x4d7d30 */
    static void CC_CDECL SetTexts(int campaign, int mission); /* 0x4d8d70 */
    static void CC_CDECL StaticInit();                       /* 0x4d7d90: CRT static initializer of the map formats */
    static void CC_CDECL InitMapFormats();                   /* 0x4d7da0 */
    static void CC_CDECL RegisterDestroyMapFormats();        /* 0x4d7fc0: atexit(DestroyMapFormats) */
    static void CC_CDECL DestroyMapFormats();                /* 0x4d7fd0 */
    static void CC_CDECL StaticInitScroller();               /* 0x545170: CRT static initializer of the dialog's scroller */
    static void CC_CDECL InitScroller();                     /* 0x545180: CTextScroller::Init of dialog 5 */
    static void CC_CDECL RegisterDestroyScroller();          /* 0x5451a0: atexit(DestroyScroller) */
    static void CC_CDECL DestroyScroller();                  /* 0x5451b0 (empty in the original) */
    static void CC_CDECL InitDialog();                       /* 0x5451c0: the dialog's open handler */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x5452d0: dialog 5 */

    int     m_campaign;     /* +4: 5..10 (see SetTexts); the campaign of the param's low word */
    int     m_mission;      /* +8: 0-based */
    uint8_t m_previewShown; /* +0xc: cleared by the close event 0x78 (the original keeps the field) */
};
static_assert(offsetof(CStateMDBriefing, m_campaign) == 0x4, "CStateMDBriefing::m_campaign at +4");
static_assert(offsetof(CStateMDBriefing, m_mission) == 0x8, "CStateMDBriefing::m_mission at +8");
static_assert(offsetof(CStateMDBriefing, m_previewShown) == 0xC, "CStateMDBriefing::m_previewShown at +0xC");
static_assert(sizeof(CStateMDBriefing) == 0x10, "CStateMDBriefing is the 0x10-byte object of the factory");
}

::game::states::addons::CStateMDBriefing *CC_THISCALL S4R_CStateMDBriefing_ctor(::game::states::addons::CStateMDBriefing *self, int param);
::game::states::addons::CStateMDBriefing *CC_THISCALL S4R_CStateMDBriefing_DeletingDtor(::game::states::addons::CStateMDBriefing *self, int flags);
void CC_THISCALL S4R_CStateMDBriefing_dtor(::game::states::addons::CStateMDBriefing *self);
bool CC_THISCALL S4R_CStateMDBriefing_Run(::game::states::addons::CStateMDBriefing *self);
bool CC_THISCALL S4R_CStateMDBriefing_HandleEvent(::game::states::addons::CStateMDBriefing *self, const engine::CEvn_Event *ev);
void CC_THISCALL S4R_CStateMDBriefing_Open(::game::states::addons::CStateMDBriefing *self);
bool CC_THISCALL S4R_CStateMDBriefing_CreateGui(::game::states::addons::CStateMDBriefing *self, void *guiSet);

#endif
