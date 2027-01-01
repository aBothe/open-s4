/* game/states/CStateBriefing.hpp - part of the rebuilt S4_Main.exe */
#pragma once

#include "game/unnamed/StaticStringsAt7B43D8.hpp"
#include "msvc6.h"
#include "game/states/CGameState.hpp"
#include "msvc6_string.h"
#include "game/CTextScroller.hpp"

/* a single-player state of CStateLocalType.cpp: created by its factory (the address the state list
 * stores, hooked), keeps the size of the original and has its own vtable */
namespace game::states::campaigns {
class CStateBriefing final : public CGameState {       /* mission briefing (dialog 0xA); 0x10 bytes, vtable 0x5D8A54 */
public:

    static uint8_t &RenderInit() { static uint8_t value{}; return value; } /* 0x7B442A */
    static uint8_t &IsCampaign() { static uint8_t value{}; return value; } /* 0x7B4424 */
    static uint8_t &PictureShown() { static uint8_t value{}; return value; } /* 0x7B4425 */
    static int &Campaign() { static int value{}; return value; } /* 0x7B441C */
    static int &Mission() { static int value{}; return value; } /* 0x7B4420 */
    static DWORD &LastRender() { static DWORD value{}; return value; }
    /* std::string formats built by static initializers (0x4C0F20, 0x4C1120), index campaign - 1:
       "Map\Campaign\roman%02i.map"..., "Snd\Campaign\roman%02i.mp3"... */
    static msvc6::MsvcString *CampaignMapFormats() { static msvc6::MsvcString formats[6]{}; return formats; } /* 0x7B4430 */
    static msvc6::MsvcString *CampaignSpeechFormats() { static msvc6::MsvcString formats[6]{}; return formats; } /* 0x7B4490 */
    static void CC_CDECL InitMapFormats();         /* 0x4C0F20: the static initializer's part for CampaignMapFormats() */
    static void CC_CDECL InitSpeechFormats();      /* 0x4C1120: the static initializer's part for CampaignSpeechFormats() */
    /* [campaign * 12 + mission] */
    static const int *BriefingImages();

    /* the texts of the briefing dialog: std::strings at fixed addresses, filled by the briefing states and the save loader */
    static msvc6::MsvcString &TitleText() { return ::game::unnamed::StaticStringsAt7B43D8::Instance().stringAt04; }    /* control 0x814 */
    static msvc6::MsvcString &BodyText() { return ::game::unnamed::StaticStringsAt7B43D8::Instance().stringAt14; }     /* the scrolling text */
    static msvc6::MsvcString &SubtitleText() { return ::game::unnamed::StaticStringsAt7B43D8::Instance().stringAt24; } /* control 0x815 */
    static msvc6::MsvcString &PictureText() { return ::game::unnamed::StaticStringsAt7B43D8::Instance().stringAt34; }  /* control 0x80A */
    explicit CStateBriefing(int param);            /* 0x4c1310: param = mission << 16 | campaign */
    ~CStateBriefing() override;                    /* 0x4c15f0 (deleting: 0x4c15d0) */
    bool Run() override;                           /* 0x4c1ee0 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4c1640 */
    void ShowPreview(bool show);                   /* 0x4c1f70 */
    void Open();                                   /* 0x4c2030 */
    bool CreateGui(void *guiSet);                  /* 0x4c22d0 */
    static CGameState *CC_CDECL Create(int param); /* 0x4c0eb0 */
    /* 0x534420 (cdecl, no arguments; ret; eax = the scroller): sets up the single player's briefing scroller (0xA0A548) with
       controls 0x809, 0x818 and dialog 0xA. Owner is a guess (the briefing state); the caller is not known yet. */
    static ::game::CTextScroller *CC_CDECL InitBodyScroller();
    static void CC_CDECL SetTexts(int campaign, int mission); /* 0x4c2420 */
    static bool CC_CDECL CopyGfx35To1();           /* 0x4d0670: copies GFX\35.* over GFX\1.* (ten extensions); false if a copy fails */

    int     m_campaign;     /* +4: 0 = no campaign (map chosen elsewhere), 1 Romans, 2 Vikings, 3 Mayas, 4 Dark Tribe */
    int     m_mission;      /* +8: 0-based */
    uint8_t m_previewShown; /* +0xc: minimap drawn into the preview image */
};
}
::game::states::campaigns::CStateBriefing *CC_THISCALL S4R_CStateBriefing_ctor(::game::states::campaigns::CStateBriefing *self, int param);
::game::states::campaigns::CStateBriefing *CC_THISCALL S4R_CStateBriefing_DeletingDtor(::game::states::campaigns::CStateBriefing *self, int flags);
void CC_THISCALL S4R_CStateBriefing_dtor(::game::states::campaigns::CStateBriefing *self);
bool CC_THISCALL S4R_CStateBriefing_Run(::game::states::campaigns::CStateBriefing *self);
bool CC_THISCALL S4R_CStateBriefing_HandleEvent(::game::states::campaigns::CStateBriefing *self, const engine::CEvn_Event *ev);
void CC_THISCALL S4R_CStateBriefing_Open(::game::states::campaigns::CStateBriefing *self);
void CC_THISCALL S4R_CStateBriefing_ShowPreview(::game::states::campaigns::CStateBriefing *self, bool show);
bool CC_THISCALL S4R_CStateBriefing_CreateGui(::game::states::campaigns::CStateBriefing *self, void *guiSet);
::game::CTextScroller *CC_CDECL S4R_CStateBriefing_InitBodyScroller(); /* 0x534420 (cdecl, ret; eax = scroller) */

/* not part of the original: starts the map file named on the command line (CStateBriefing.cpp); false when none is named
   or it cannot be started */
bool S4R_StartMapFromCommandLine();
bool  CC_CDECL    S4R_BriefingDialogProc(int event, int ctrl, int param);                     /* 0x534570 */
void  CC_CDECL    S4R_InitBriefingDialog();                                                   /* 0x534460 */
