/* game/states/CStateEcoStatistic.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEECOSTATISTIC_HPP
#define S4R_CSTATEECOSTATISTIC_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The statistics of an economy game (state factory 0x4C3780, vtable 0x5D8DE4; 4 bytes), shown after the game
   ends instead of CStateEndStatistic when the game type is an economy game (CStateGame::Run). Dialog 0x16 with
   the procedure DialogProc (0x542C60, CStateEcoStatistic_DialogProc.cpp). Esc (key 0x0D) closes it; Esc (key 0x0B) sends
   command 0x5D, which this state does not handle. */
namespace game::states::menus {
class CStateEcoStatistic final : public CGameState {
public:

    static uint8_t &RenderInit() { static uint8_t value{}; return value; } /* 0x7B457C: bit 0: the last render time is set */
    static DWORD &LastRender() { static DWORD value{}; return value; } /* 0x7B4578 */

    explicit CStateEcoStatistic(int param);           /* 0x4c37e0 */
    ~CStateEcoStatistic() override;                   /* 0x4c3880 (deleting: 0x4c3860) */
    bool Run() override;                              /* 0x4c39f0 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4c38d0 */
    void Open();                                      /* 0x4c3a60 */
    bool CreateGui(void *guiSet);                     /* 0x4c3d00, a copy of 0x4d6050 for dialog 0x16 */
    static CGameState *CC_CDECL Create(int param);    /* 0x4c3780 */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x542c60: the message procedure of dialog 0x16 */
};
}
::game::states::menus::CStateEcoStatistic *CC_THISCALL S4R_CStateEcoStatistic_ctor(::game::states::menus::CStateEcoStatistic *self, int param);
::game::states::menus::CStateEcoStatistic *CC_THISCALL S4R_CStateEcoStatistic_DeletingDtor(::game::states::menus::CStateEcoStatistic *self, int flags);
void CC_THISCALL S4R_CStateEcoStatistic_dtor(::game::states::menus::CStateEcoStatistic *self);
bool CC_THISCALL S4R_CStateEcoStatistic_Run(::game::states::menus::CStateEcoStatistic *self);
bool CC_THISCALL S4R_CStateEcoStatistic_HandleEvent(::game::states::menus::CStateEcoStatistic *self, const engine::CEvn_Event *ev);
void CC_THISCALL S4R_CStateEcoStatistic_Open(::game::states::menus::CStateEcoStatistic *self);
bool CC_THISCALL S4R_CStateEcoStatistic_CreateGui(::game::states::menus::CStateEcoStatistic *self, void *guiSet);

#endif
