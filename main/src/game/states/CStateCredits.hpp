/* game/states/CStateCredits.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATECREDITS_HPP
#define S4R_CSTATECREDITS_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The credits (state factory 0x4C3270, vtable 0x5D8D00; 4 bytes): four scrolling dialogs (0xE-0x11) whose
   dialog procedures (0x534DE0, 0x534A90, 0x534A80, 0x534A70) and scroll step (0x534CB0) are original. Any key
   or mouse click ends it with command 0x6D, which returns to the main menu. */
namespace game::states {
class CStateCredits : public CGameState {
public:
    explicit CStateCredits(int param);              /* 0x4c32d0 */
    ~CStateCredits() override;                      /* 0x4c3370 (deleting: 0x4c3350) */
    bool Run() override;                            /* 0x4c3620 */
    bool HandleEvent(const CEvn_Event *ev) override; /* 0x4c3410 */
    void Open();                                    /* 0x4c3690 */
    static CGameState *CC_CDECL Create(int param);  /* 0x4c3270 */
};
}
S4R_STATE_HOOKS(CStateCredits)

#endif
