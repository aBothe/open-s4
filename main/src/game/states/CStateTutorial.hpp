/* game/states/CStateTutorial.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATETUTORIAL_HPP
#define S4R_CSTATETUTORIAL_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The tutorial menu (state factory 0x4DD060, vtable 0x5DA494; 4 bytes) of the main menu's "Introduction"
   button: dialog 0xB (its dialog procedure 0x5433B0 is original) lists the tutorial missions; command 0x68
   loads the chosen tutorial map and starts the game. */
namespace game::states {
class CStateTutorial : public CGameState {
public:
    explicit CStateTutorial(int param);              /* 0x4dd0c0 */
    ~CStateTutorial() override;                      /* 0x4dd160 (deleting: 0x4dd140) */
    bool Run() override;                             /* 0x4dd6e0 */
    bool HandleEvent(const CEvn_Event *ev) override; /* 0x4dd1b0 */
    void Open();                                     /* 0x4dd750 */
    static CGameState *CC_CDECL Create(int param);   /* 0x4dd060 */

private:
    bool StartTutorial(int index);                   /* the case of command 0x68 of HandleEvent */
};
}
S4R_STATE_HOOKS(CStateTutorial)

#endif
