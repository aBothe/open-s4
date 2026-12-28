/* game/states/CStateMessageBox.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEMESSAGEBOX_HPP
#define S4R_CSTATEMESSAGEBOX_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The message box state (state factory 0x4DC020, vtable 0x5DA1F8; 4 bytes): shows a text in the error dialog
   (dialog 0x14, its dialog procedure 0x53EF70 is original) until Esc, Space or the dialog's button. The parameter
   is a text id, or (from 0xEFC up) a pointer to the text. */
namespace game::states::menus {
class CStateMessageBox : public CGameState {
public:

    static uint8_t &RenderInit() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x007B8920)); }
    static DWORD &LastRender() { return GAME_VAR(DWORD, EXE_ADDRESS(0x007B891C)); }

    explicit CStateMessageBox(int param);             /* 0x4dc080 */
    ~CStateMessageBox() override;                     /* 0x4dc260 (deleting: 0x4dc240) */
    bool Run() override;                              /* 0x4dc380 */
    bool HandleEvent(const engine::CEvn_Event *ev) override;  /* 0x4dc2b0 */
    void Open();                                      /* 0x4dc3f0 */
    bool CreateGui(void *guiSet);                     /* 0x4dc690, a copy of 0x4d6050 for dialog 0x14 */
    static CGameState *CC_CDECL Create(int param);    /* 0x4dc020 */
};
}
::game::states::menus::CStateMessageBox *CC_THISCALL S4R_CStateMessageBox_ctor(::game::states::menus::CStateMessageBox *self, int param);
::game::states::menus::CStateMessageBox *CC_THISCALL S4R_CStateMessageBox_DeletingDtor(::game::states::menus::CStateMessageBox *self, int flags);
void CC_THISCALL S4R_CStateMessageBox_dtor(::game::states::menus::CStateMessageBox *self);
bool CC_THISCALL S4R_CStateMessageBox_Run(::game::states::menus::CStateMessageBox *self);
bool CC_THISCALL S4R_CStateMessageBox_HandleEvent(::game::states::menus::CStateMessageBox *self, const engine::CEvn_Event *ev);
void CC_THISCALL S4R_CStateMessageBox_Open(::game::states::menus::CStateMessageBox *self);
bool CC_THISCALL S4R_CStateMessageBox_CreateGui(::game::states::menus::CStateMessageBox *self, void *guiSet);

#endif
