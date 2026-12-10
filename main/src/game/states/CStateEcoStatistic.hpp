/* game/states/CStateEcoStatistic.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEECOSTATISTIC_HPP
#define S4R_CSTATEECOSTATISTIC_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The statistics of an economy game (state factory 0x4C3780, vtable 0x5D8DE4; 4 bytes), shown after the game
   ends instead of CStateEndStatistic when the game type is an economy game (CStateGame::Run). Dialog 0x16 with
   the procedure 0x542C60 (original). Esc (key 0x0D) closes it; Esc (key 0x0B) sends command 0x5D, which this state
   does not handle. */
namespace game::states {
class CStateEcoStatistic : public CGameState {
public:
    explicit CStateEcoStatistic(int param);           /* 0x4c37e0 */
    ~CStateEcoStatistic() override;                   /* 0x4c3880 (deleting: 0x4c3860) */
    bool Run() override;                              /* 0x4c39f0 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4c38d0 */
    void Open();                                      /* 0x4c3a60 */
    bool CreateGui(void *guiSet);                     /* 0x4c3d00, a copy of 0x4d6050 for dialog 0x16 */
    static CGameState *CC_CDECL Create(int param);    /* 0x4c3780 */
};
}
game::states::CStateEcoStatistic *CC_THISCALL S4R_CStateEcoStatistic_ctor(game::states::CStateEcoStatistic *self, int param);
game::states::CStateEcoStatistic *CC_THISCALL S4R_CStateEcoStatistic_DeletingDtor(game::states::CStateEcoStatistic *self, int flags);
void CC_THISCALL S4R_CStateEcoStatistic_dtor(game::states::CStateEcoStatistic *self);
bool CC_THISCALL S4R_CStateEcoStatistic_Run(game::states::CStateEcoStatistic *self);
bool CC_THISCALL S4R_CStateEcoStatistic_HandleEvent(game::states::CStateEcoStatistic *self, const engine::CEvn_Event *ev);
void CC_THISCALL S4R_CStateEcoStatistic_Open(game::states::CStateEcoStatistic *self);
bool CC_THISCALL S4R_CStateEcoStatistic_CreateGui(game::states::CStateEcoStatistic *self, void *guiSet);

#endif
