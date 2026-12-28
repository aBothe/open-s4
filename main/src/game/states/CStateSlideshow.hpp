/* game/states/CStateSlideshow.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATESLIDESHOW_HPP
#define S4R_CSTATESLIDESHOW_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"
#include "engine/GfxGuiSurfaceDescription.hpp"

/* The slideshow (state factory 0x4DC8E0 = STATE_STARTUP, vtable 0x5DA3B0, 12 bytes). Parameter 0: the startup
 * slides before the intro videos and the main menu (CGameStateHandler::Init). Parameter 1 (pushed by the main
 * menu): when it ends, the file DEMO.HTM of the game folder is opened with the shell. A key (0x20) or a click
 * (event 7) ends it. */
namespace game::states::menus {
class CStateSlideshow : public CGameState {
public:

    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B8928)); }
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B892C)); }
    static int32_t &SurfaceMode() { return GAME_VAR(int32_t, EXE_ADDRESS(0x007B8A08)); } /* the mode of the slides (CreateSlideSurface) */
    static engine::GfxGuiSurfaceDescription &Desc() { return GAME_VAR(engine::GfxGuiSurfaceDescription, EXE_ADDRESS(0x007B89F0)); }
    static int32_t &Surface() { return GAME_VAR(int32_t, EXE_ADDRESS(0x00653E60)); } /* the GUI surface handle of the slides */
    static int32_t &KeyCount() { return GAME_VAR(int32_t, EXE_ADDRESS(0x007B8A0C)); } /* incremented by CountKeyPress; the body reads it (0..10) */

    explicit CStateSlideshow(int mode);               /* 0x4dc940 */
    ~CStateSlideshow() override;                      /* 0x4dc9e0 (deleting: 0x4dc9c0) */
    bool Run() override;                              /* 0x4dcd70 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4dcca0 */
    static CGameState *CC_CDECL Create(int mode);     /* 0x4dc8e0 */
    /* 0x4e1e80 (cdecl, no arguments; al = the result): the counter at 0x7B8A0C is incremented, then the original body
       0x4E1E90 runs (not rebuilt) and its al is returned. The hook (S4R_CStateSlideshow_CountKeyPress) patches the first
       5 bytes of the 6-byte inc; the thunk does the inc itself, so nothing else of the entry runs. */
    static bool CC_CDECL CountKeyPress();
    /* 0x4e1db0 (cdecl, one argument: the mode; ret 0; al = result): the GUI surface of the slides (0x653E60) and the
       description at 0x7B89F0. The counter at 0x7B8A0C is reset to 0. Returns false when the surface cannot be created. */
    static bool CC_CDECL CreateSlideSurface(int mode);
    /* 0x4e1e90 (cdecl, no arguments; ret 0; al = result): loads the upsell or downsell bitmap of the counter (the file name
       by the mode at 0x7B8A08), draws it on the GUI surface and returns true; false when no bitmap is found below 10. */
    static bool CC_CDECL CountKeyBody();

    bool m_failed;    /* +4: the GUI surface of the slides could not be created: the state ends at once */
    int  m_mode;      /* +8 */
};
}

bool CC_THISCALL S4R_CStateSlideshow_Run(::game::states::menus::CStateSlideshow *self);
bool CC_THISCALL S4R_CStateSlideshow_HandleEvent(::game::states::menus::CStateSlideshow *self, const engine::CEvn_Event *ev);
::game::states::menus::CStateSlideshow *CC_THISCALL S4R_CStateSlideshow_ctor(::game::states::menus::CStateSlideshow *self, int mode);
::game::states::menus::CStateSlideshow *CC_THISCALL S4R_CStateSlideshow_DeletingDtor(::game::states::menus::CStateSlideshow *self, int flags);
void CC_THISCALL S4R_CStateSlideshow_dtor(::game::states::menus::CStateSlideshow *self);
bool CC_CDECL S4R_CStateSlideshow_CountKeyPress(); /* 0x4e1e80 */
bool CC_CDECL S4R_CStateSlideshow_CreateSlideSurface(int mode); /* 0x4e1db0 */
bool CC_CDECL S4R_CStateSlideshow_CountKeyBody(); /* 0x4e1e90 */

#endif
