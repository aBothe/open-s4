/* game/states/CStateTutorial.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATETUTORIAL_HPP
#define S4R_CSTATETUTORIAL_HPP

#include "util/MapFileNameFormats.hpp"
#include "config/ConfigVariables.hpp"
#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The tutorial menu (state factory 0x4DD060, vtable 0x5DA494; 4 bytes) of the main menu's "Introduction"
   button: dialog 0xB (its dialog procedure 0x5433B0 is original) lists the tutorial missions; command 0x68
   loads the chosen tutorial map and starts the game. */
namespace game::states::menus {
class CStateTutorial final : public CGameState {
public:

    static msvc6::MsvcString * MapFormat() { return &::util::MapFileNameFormats::tutorial; } /* printf format of the tutorial maps' names */


    static int &Tutorial7B8940() { static int value{}; return value; }
    static int &Tutorial7B8944() { static int value{}; return value; }
    static int &Cfg7B8C60() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_Tutorial); }
    static uint8_t &RenderInit() { static uint8_t value{}; return value; }
    static DWORD &LastRender() { static DWORD value{}; return value; }

    explicit CStateTutorial(int param);              /* 0x4dd0c0 */
    ~CStateTutorial() override;                      /* 0x4dd160 (deleting: 0x4dd140) */
    bool Run() override;                             /* 0x4dd6e0 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4dd1b0 */
    void Open();                                     /* 0x4dd750 */
    static CGameState *CC_CDECL Create(int param);   /* 0x4dd060 */
    static void CC_CDECL FillDialogTexts();         /* 0x5431f0 (cdecl, no arguments; ret 0): the texts of dialog 0xB, called by its procedure */

private:
    bool StartTutorial(int index);                   /* the case of command 0x68 of HandleEvent */
};
}
::game::states::menus::CStateTutorial *CC_THISCALL S4R_CStateTutorial_ctor(::game::states::menus::CStateTutorial *self, int param);
::game::states::menus::CStateTutorial *CC_THISCALL S4R_CStateTutorial_DeletingDtor(::game::states::menus::CStateTutorial *self, int flags);
void CC_THISCALL S4R_CStateTutorial_dtor(::game::states::menus::CStateTutorial *self);
bool CC_THISCALL S4R_CStateTutorial_Run(::game::states::menus::CStateTutorial *self);
bool CC_THISCALL S4R_CStateTutorial_HandleEvent(::game::states::menus::CStateTutorial *self, const engine::CEvn_Event *ev);
void CC_THISCALL S4R_CStateTutorial_Open(::game::states::menus::CStateTutorial *self);
bool CC_CDECL S4R_CStateTutorial_DialogProc(int event, int ctrl, int param); /* 0x5433B0: GuiDialogProc of dialog 0xB */

#endif
