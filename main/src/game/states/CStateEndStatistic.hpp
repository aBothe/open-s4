/* game/states/CStateEndStatistic.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEENDSTATISTIC_HPP
#define S4R_CSTATEENDSTATISTIC_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* a single-player state of CStateLocalType.cpp: created by its factory (the address the state list
 * stores, hooked), keeps the size of the original and has its own vtable */
namespace game::states {
class CStateEndStatistic : public CGameState {   /* statistics after a game (dialog 0xD); 4 bytes, vtable 0x5D8EC8 */
public:
    explicit CStateEndStatistic(int param);        /* 0x4c3f30 */
    ~CStateEndStatistic() override;                /* 0x4c4050 (deleting: 0x4c4030) */
    bool Run() override;                           /* 0x4c4370 */
    bool HandleEvent(const CEvn_Event *ev) override; /* 0x4c40a0 */
    void Open();                                   /* 0x4c43e0 */
    bool CreateGui(void *guiSet);                  /* 0x4c4680 */
    static CGameState *CC_CDECL Create(int param); /* 0x4c3ed0 */
};
}
S4R_STATE_HOOKS(CStateEndStatistic)
bool CC_THISCALL S4R_CStateEndStatistic_CreateGui(CStateEndStatistic *self, void *guiSet);

#endif
