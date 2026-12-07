/* game/savegame/CStateLoadType.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATELOADTYPE_HPP
#define S4R_CSTATELOADTYPE_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* "Load Game": the choice of the kind of save game (dialog 5), CStateLoadGame.cpp; 4 bytes, vtable 0x5D9290 */
namespace game::savegame {
class CStateLoadType : public CGameState {
public:
    explicit CStateLoadType(int param);            /* 0x4cb990 */
    ~CStateLoadType() override;                    /* 0x4cba20 (deleting: 0x4cba00) */
    bool Run() override;                           /* 0x4cbd00 */
    bool HandleEvent(const CEvn_Event *ev) override; /* 0x4cba70 */
    void Open();                                   /* 0x4cbd70 */
    static CGameState *CC_CDECL Create(int param); /* 0x4cb930 */
};
}
S4R_STATE_HOOKS(CStateLoadType)

#endif
