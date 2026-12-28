/* game/states/campaigns/CStateXMD3Campaigns.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEXMD3CAMPAIGNS_HPP
#define S4R_CSTATEXMD3CAMPAIGNS_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The Mission CD 3 campaigns menu: factory 0x4DF860 (4-byte alloc, ctor 0x4DF8C0), the state (4 bytes, vtable 0x5DA824).
 * Its start screen is dialog 0 of the Mission CD 3 (::addons::CMissionCD3, procedure 0x549D70). Its campaigns are 0x15..0x18;
 * the back command goes to the main menu. */
namespace game::states::addons {
class CStateXMD3Campaigns : public CGameState {
public:

    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B89AA)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B89AC)); }
    static int &ProgressCamp15() { return GAME_VAR(int, EXE_ADDRESS(0x007B4548)); } /* GetCampaignProgress(0x15) */
    static int &ProgressCamp17() { return GAME_VAR(int, EXE_ADDRESS(0x007B4550)); } /* GetCampaignProgress(0x17) */
    static int &ProgressCamp16() { return GAME_VAR(int, EXE_ADDRESS(0x007B454C)); } /* GetCampaignProgress(0x16) */
    static int &ProgressCamp18() { return GAME_VAR(int, EXE_ADDRESS(0x007B4554)); } /* GetCampaignProgress(0x18) */

    explicit CStateXMD3Campaigns(int unused);                /* 0x4df8c0 */
    ~CStateXMD3Campaigns() override;                         /* 0x4df9a0 (deleting: 0x4df980) */
    bool Run() override;                                     /* 0x4dfc90 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4df9f0 */
    void Open();                                             /* 0x4dfd00 */
    static CGameState *CC_CDECL Create(int unused);          /* 0x4df860 */
    static void InitButtons();                               /* 0x549d10: the difficulty radio */
    static bool CC_CDECL DialogProc(int event, int ctrl, int param); /* 0x549d70: dialog 0 */
};
static_assert(sizeof(CStateXMD3Campaigns) == 4, "CStateXMD3Campaigns is the 4-byte object of the factory");
}

void CC_CDECL S4R_CStateXMD3Campaigns_InitButtons();
bool CC_THISCALL S4R_CStateXMD3Campaigns_Run(::game::states::addons::CStateXMD3Campaigns *self);
bool CC_THISCALL S4R_CStateXMD3Campaigns_HandleEvent(::game::states::addons::CStateXMD3Campaigns *self, const engine::CEvn_Event *ev);
::game::states::addons::CStateXMD3Campaigns *CC_THISCALL S4R_CStateXMD3Campaigns_ctor(::game::states::addons::CStateXMD3Campaigns *self, int unused);
::game::states::addons::CStateXMD3Campaigns *CC_THISCALL S4R_CStateXMD3Campaigns_DeletingDtor(::game::states::addons::CStateXMD3Campaigns *self, int flags);
void CC_THISCALL S4R_CStateXMD3Campaigns_dtor(::game::states::addons::CStateXMD3Campaigns *self);
void CC_THISCALL S4R_CStateXMD3Campaigns_Open(::game::states::addons::CStateXMD3Campaigns *self);

#endif
