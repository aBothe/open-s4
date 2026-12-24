/* game/savegame/CStateLoadGame.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATELOADGAME_HPP
#define S4R_CSTATELOADGAME_HPP

#include "msvc6.h"
#include "engine/IEventEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/states/CGameState.hpp"
#include "game/savegame/SaveEntry.hpp"

/* the list of the save games of one kind (dialog 6), CStateLoadGame.cpp; 0xC bytes, vtable 0x5D91A0 */
namespace game::states::menus {
class CStateLoadGame : public ::game::states::CGameState {
public:
    int saveType; /* +4: game kind (CGameSettings +0x290) the saves must have: 3 single player, 1 / 2 network */
    int subType;  /* +8: passed to the save list, which does not use it */

    explicit CStateLoadGame(int param);            /* 0x4cac50: 0 -> (3, 4), 1 -> (3, 1), 2 -> (1, 0), 3 -> (2, 0) */
    ~CStateLoadGame() override;                    /* 0x4cad70 (deleting: 0x4cad50) */
    bool Run() override;                           /* 0x4caff0 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4cadc0 */
    void Open();                                   /* 0x4cb060 */
    static ::game::states::CGameState *CC_CDECL Create(int param); /* 0x4cab50 */
    static SaveEntry **&SaveList() { return GAME_VAR(SaveEntry **, 0x007B65F4); } /* = the save table once a list was built */
    static msvc6::MsvcString &SaveName() { return *reinterpret_cast<msvc6::MsvcString *>(0x007B65FC); } /* the save chosen in the list (without ".exe") */
    static SaveEntry **SaveTable() { return reinterpret_cast<SaveEntry **>(0x007B6618); } /* SaveEntry *[1000] */
    static int &SaveCount() { return GAME_VAR(int, 0x007B65F8); }
    static uint8_t &SaveIsNetGame() { return GAME_VAR(uint8_t, 0x007B660C); } /* the current game is a network game (kind 2) */
};
}

/* the hook entry points of S4R_STATE_HOOKS (game/states/CGameState.hpp), written out here: the macro takes the
   class name unqualified, and this class lives in ::game::savegame */
::game::states::menus::CStateLoadGame *CC_THISCALL S4R_CStateLoadGame_ctor(::game::states::menus::CStateLoadGame *self, int param);
::game::states::menus::CStateLoadGame *CC_THISCALL S4R_CStateLoadGame_DeletingDtor(::game::states::menus::CStateLoadGame *self, int flags);
void CC_THISCALL S4R_CStateLoadGame_dtor(::game::states::menus::CStateLoadGame *self);
bool CC_THISCALL S4R_CStateLoadGame_Run(::game::states::menus::CStateLoadGame *self);
bool CC_THISCALL S4R_CStateLoadGame_HandleEvent(::game::states::menus::CStateLoadGame *self, const engine::CEvn_Event *ev);
void CC_THISCALL S4R_CStateLoadGame_Open(::game::states::menus::CStateLoadGame *self);

/* the save list (globals at 0x7B65F0..0x7B660C and the table at 0x7B6618) */
void CC_CDECL     S4R_BuildSaveList(int saveType, int subType, int unused);                     /* 0x4cb080 */
void CC_CDECL     S4R_FreeSaveList();                                                           /* 0x4cb520 */
bool CC_CDECL     S4R_ReadSaveHeader(const char *path, int saveType, int unused, msvc6::MsvcString *text); /* 0x4cb600 */
void CC_CDECL     S4R_ReadSaveSettings(msvc6::MsvcString *path, ::game::CGameSettings *gs, void *header);   /* 0x4e69f0: settings from a save header */
bool CC_CDECL     S4R_LoadSave(msvc6::MsvcString name);                                         /* 0x4d5c50: the loader, destroys name */
bool CC_CDECL     S4R_LoadTypeDialogProc(int event, int ctrl, int param);                       /* 0x53c680, dialog 5 */
void CC_CDECL     S4R_InitLoadTypeDialog();                                                     /* 0x53c650 */
bool CC_CDECL     S4R_LoadGameDialogProc(int event, int ctrl, int param);                       /* 0x53c070, dialog 6 */
void CC_CDECL     S4R_InitLoadGameDialog();                                                     /* 0x53c040 */
void CC_CDECL     S4R_SelectSaveRow(int row);                                                   /* 0x55e480: in-game save dialog */
void CC_CDECL     S4R_UpdateSaveListRows();                                                     /* 0x53bd70 */

#endif
