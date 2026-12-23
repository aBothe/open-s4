/* game/states/CStateEndStatistic.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEENDSTATISTIC_HPP
#define S4R_CSTATEENDSTATISTIC_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* a single-player state of CStateLocalType.cpp: created by its factory (the address the state list
 * stores, hooked), keeps the size of the original and has its own vtable */
namespace game::states::menus {
class CStateEndStatistic : public CGameState {   /* statistics after a game (dialog 0xD); 4 bytes, vtable 0x5D8EC8 */
public:
    explicit CStateEndStatistic(int param);        /* 0x4c3f30 */
    ~CStateEndStatistic() override;                /* 0x4c4050 (deleting: 0x4c4030) */
    bool Run() override;                           /* 0x4c4370 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4c40a0 */
    void Open();                                   /* 0x4c43e0 */
    bool CreateGui(void *guiSet);                  /* 0x4c4680 */
    static CGameState *CC_CDECL Create(int param); /* 0x4c3ed0 */
    static void CC_CDECL InitStatistic();          /* 0x5413e0: the dialog's header and player rows (_Statistic.cpp) */
    static void CC_CDECL UpdateStatistic();        /* 0x540cf0: the value columns of the page (_Statistic.cpp) */
};
}
::game::states::menus::CStateEndStatistic *CC_THISCALL S4R_CStateEndStatistic_ctor(::game::states::menus::CStateEndStatistic *self, int param);
::game::states::menus::CStateEndStatistic *CC_THISCALL S4R_CStateEndStatistic_DeletingDtor(::game::states::menus::CStateEndStatistic *self, int flags);
void CC_THISCALL S4R_CStateEndStatistic_dtor(::game::states::menus::CStateEndStatistic *self);
bool CC_THISCALL S4R_CStateEndStatistic_Run(::game::states::menus::CStateEndStatistic *self);
bool CC_THISCALL S4R_CStateEndStatistic_HandleEvent(::game::states::menus::CStateEndStatistic *self, const engine::CEvn_Event *ev);
void CC_THISCALL S4R_CStateEndStatistic_Open(::game::states::menus::CStateEndStatistic *self);
bool CC_THISCALL S4R_CStateEndStatistic_CreateGui(::game::states::menus::CStateEndStatistic *self, void *guiSet);

#endif
