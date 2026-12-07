/* game/states/campaigns/CStateCampaign3X3.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATECAMPAIGN3X3_HPP
#define S4R_CSTATECAMPAIGN3X3_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* a single-player state of CStateLocalType.cpp: created by its factory (the address the state list
 * stores, hooked), keeps the size of the original and has its own vtable */
namespace game::states::campaigns {
class CStateCampaign3X3 : public CGameState {    /* "The Three Races Campaign" (dialog 8); 4 bytes, vtable 0x5D8B38 */
public:
    explicit CStateCampaign3X3(int param);         /* 0x4c2a70 */
    ~CStateCampaign3X3() override;                 /* 0x4c2b10 (deleting: 0x4c2af0) */
    bool Run() override;                           /* 0x4c2ce0 */
    bool HandleEvent(const CEvn_Event *ev) override; /* 0x4c2b60 */
    void Open();                                   /* 0x4c2d50 */
    static CGameState *CC_CDECL Create(int param); /* 0x4c2a10 */
};
}
S4R_STATE_HOOKS(CStateCampaign3X3)

#endif
