/* game/states/campaigns/CStateCampaign3X3.hpp - part of the rebuilt S4_Main.exe */
#pragma once

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* a single-player state of CStateLocalType.cpp: created by its factory (the address the state list
 * stores, hooked), keeps the size of the original and has its own vtable */
namespace game::states::campaigns {
class CStateCampaign3X3 final : public CGameState {    /* "The Three Races Campaign" (dialog 8); 4 bytes, vtable 0x5D8B38 */
public:

    static uint8_t * MiscData01() { static uint8_t data[0x104]{}; return data + 4; } /* 0x7B8D10: Data01..04, 16 encrypted bytes; SetCampaignProgress does not check its index, hence the room around them */


    static uint8_t &RenderInit() { static uint8_t value{}; return value; } /* 0x7B4558 */
    static DWORD &LastRender() { static DWORD value{}; return value; } /* 0x7B455C */
    static int &MiscData05() { static int value{}; return value; } /* 0x7B8CB8 */
    /* 0x655520: the key "Data05" of the campaign progress in Config\MiscData2.cfg (GetInt and write of MiscData05) */
    static const char *Data05Key() { return "Data05"; }
    static int &MiscData06() { static int value{}; return value; } /* 0x7B8CCC */
    static int &MiscData07() { static int value{}; return value; } /* 0x7B8CB4 */

    explicit CStateCampaign3X3(int param);         /* 0x4c2a70 */
    ~CStateCampaign3X3() override;                 /* 0x4c2b10 (deleting: 0x4c2af0) */
    bool Run() override;                           /* 0x4c2ce0 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4c2b60 */
    void Open();                                   /* 0x4c2d50 */
    static CGameState *CC_CDECL Create(int param); /* 0x4c2a10 */
    /* 0x4e9640 (cdecl, two arguments; ret 0): stores the missions won of a campaign in Config\MiscData2.cfg
       (the counterpart of 0x4E9470, S4R_GetCampaignProgress) */
    static void CC_CDECL SetCampaignProgress(int campaign, int missionsWon);
};
}
::game::states::campaigns::CStateCampaign3X3 *CC_THISCALL S4R_CStateCampaign3X3_ctor(::game::states::campaigns::CStateCampaign3X3 *self, int param);
::game::states::campaigns::CStateCampaign3X3 *CC_THISCALL S4R_CStateCampaign3X3_DeletingDtor(::game::states::campaigns::CStateCampaign3X3 *self, int flags);
void CC_THISCALL S4R_CStateCampaign3X3_dtor(::game::states::campaigns::CStateCampaign3X3 *self);
bool CC_THISCALL S4R_CStateCampaign3X3_Run(::game::states::campaigns::CStateCampaign3X3 *self);
bool CC_THISCALL S4R_CStateCampaign3X3_HandleEvent(::game::states::campaigns::CStateCampaign3X3 *self, const engine::CEvn_Event *ev);
void CC_THISCALL S4R_CStateCampaign3X3_Open(::game::states::campaigns::CStateCampaign3X3 *self);

int   CC_CDECL    S4R_GetCampaignProgress(int campaign);                                      /* 0x4e9470 */
bool  CC_CDECL    S4R_Campaign3X3DialogProc(int event, int ctrl, int param);                  /* 0x533de0 */
void  CC_CDECL    S4R_InitCampaign3X3Dialog();                                                /* 0x533bf0 */
