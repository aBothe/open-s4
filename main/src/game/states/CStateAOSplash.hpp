/* game/states/CStateAOSplash.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEAOSPLASH_HPP
#define S4R_CSTATEAOSPLASH_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"
#include "game/GuiRefreshAddOnPicture.hpp"

/* The Add-On splash (factory 0x4C06A0, vtable 0x5D8970, 4 bytes): the start screen of the add-on (dialog 8 of
 * "Menu\GuiSetAOStartscreens.dat", procedure 0x532AD0 original) shown before the add-on's menus. Esc ends it and
 * stops the music and the sounds; event 0x1F57 ends it without that. */
namespace game::states::addons {
class CStateAOSplash : public CGameState {
public:
    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B43C4)); } /* bit 0: the last render time is set */
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B43C8)); }
    static uint8_t &EscFlag() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A0A530)); } /* cleared by Esc (its use is not known) */

    explicit CStateAOSplash(int param);               /* 0x4c0700 */
    ~CStateAOSplash() override;                       /* 0x4c07a0 (deleting: 0x4c0780) */
    bool Run() override;                              /* 0x4c0860 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4c0800 */
    void Open();                                      /* 0x4c08d0 */
    bool CreateGui(void *guiSet);                     /* 0x4c0b80, a copy of 0x4d6050 for dialog 8 */
    static CGameState *CC_CDECL Create(int param);    /* 0x4c06a0 */
};
}

bool CC_THISCALL S4R_CStateAOSplash_Run(::game::states::addons::CStateAOSplash *self);
bool CC_THISCALL S4R_CStateAOSplash_HandleEvent(::game::states::addons::CStateAOSplash *self, const engine::CEvn_Event *ev);
::game::states::addons::CStateAOSplash *CC_THISCALL S4R_CStateAOSplash_ctor(::game::states::addons::CStateAOSplash *self, int param);
::game::states::addons::CStateAOSplash *CC_THISCALL S4R_CStateAOSplash_DeletingDtor(::game::states::addons::CStateAOSplash *self, int flags);
void CC_THISCALL S4R_CStateAOSplash_dtor(::game::states::addons::CStateAOSplash *self);
void CC_THISCALL S4R_CStateAOSplash_Open(::game::states::addons::CStateAOSplash *self);
bool CC_THISCALL S4R_CStateAOSplash_CreateGui(::game::states::addons::CStateAOSplash *self, void *guiSet);
bool CC_CDECL S4R_CStateAOSplash_DialogProc(int event, int ctrl, int param); /* 0x532AD0: GuiDialogProc of dialog 8 */

#endif
