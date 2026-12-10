/* game/states/campaigns/CStateMDCampaigns.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEMDCAMPAIGNS_HPP
#define S4R_CSTATEMDCAMPAIGNS_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The Mission CD campaigns menu (factory 0x4D9DC0 = the menu's state, vtable 0x5D9E68, 4 bytes): the start screens
 * of the Mission CD (addons::CMissionCD, dialog 0 of its screens, procedure 0x5462B0 original). Its buttons send the
 * commands 0x1B5A-0x1B5F: back to the main menu (Esc too), and the states of the Mission CD's campaigns. */
namespace game::states::campaigns {
class CStateMDCampaigns : public CGameState {
public:
    explicit CStateMDCampaigns(int unused);            /* 0x4d9e10 */
    ~CStateMDCampaigns() override;                     /* 0x4d9ec0 (deleting: 0x4d9ea0) */
    bool Run() override;                               /* 0x4da1e0 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4d9f10 */
    void Open();                                       /* 0x4da250 */
    static CGameState *CC_CDECL Create(int unused);    /* 0x4d9dc0 */
};
}

bool CC_THISCALL S4R_CStateMDCampaigns_Run(game::states::campaigns::CStateMDCampaigns *self);
bool CC_THISCALL S4R_CStateMDCampaigns_HandleEvent(game::states::campaigns::CStateMDCampaigns *self, const engine::CEvn_Event *ev);
game::states::campaigns::CStateMDCampaigns *CC_THISCALL S4R_CStateMDCampaigns_ctor(game::states::campaigns::CStateMDCampaigns *self, int unused);
game::states::campaigns::CStateMDCampaigns *CC_THISCALL S4R_CStateMDCampaigns_DeletingDtor(game::states::campaigns::CStateMDCampaigns *self, int flags);
void CC_THISCALL S4R_CStateMDCampaigns_dtor(game::states::campaigns::CStateMDCampaigns *self);
void CC_THISCALL S4R_CStateMDCampaigns_Open(game::states::campaigns::CStateMDCampaigns *self);

#endif
