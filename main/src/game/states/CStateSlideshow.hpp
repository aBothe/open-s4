/* game/states/CStateSlideshow.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATESLIDESHOW_HPP
#define S4R_CSTATESLIDESHOW_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The slideshow (state factory 0x4DC8E0 = STATE_STARTUP, vtable 0x5DA3B0, 12 bytes). Parameter 0: the startup
 * slides before the intro videos and the main menu (CGameStateHandler::Init). Parameter 1 (pushed by the main
 * menu): when it ends, the file DEMO.HTM of the game folder is opened with the shell. A key (0x20) or a click
 * (event 7) ends it. */
namespace game::states::menus {
class CStateSlideshow : public CGameState {
public:
    explicit CStateSlideshow(int mode);               /* 0x4dc940 */
    ~CStateSlideshow() override;                      /* 0x4dc9e0 (deleting: 0x4dc9c0) */
    bool Run() override;                              /* 0x4dcd70 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4dcca0 */
    static CGameState *CC_CDECL Create(int mode);     /* 0x4dc8e0 */
    /* 0x4e1e80 (cdecl, no arguments; al = the result): the counter at 0x7B8A0C is incremented, then the original body
       0x4E1E90 runs (not rebuilt) and its al is returned. The hook (S4R_CStateSlideshow_CountKeyPress) patches the first
       5 bytes of the 6-byte inc; the thunk does the inc itself, so nothing else of the entry runs. */
    static bool CC_CDECL CountKeyPress();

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

#endif
