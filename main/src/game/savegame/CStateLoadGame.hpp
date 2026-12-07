/* game/savegame/CStateLoadGame.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATELOADGAME_HPP
#define S4R_CSTATELOADGAME_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* the list of the save games of one kind (dialog 6), CStateLoadGame.cpp; 0xC bytes, vtable 0x5D91A0 */
namespace game::savegame {
class CStateLoadGame : public CGameState {
public:
    int saveType; /* +4: game kind (CGameSettings +0x290) the saves must have: 3 single player, 1 / 2 network */
    int subType;  /* +8: passed to the save list, which does not use it */

    explicit CStateLoadGame(int param);            /* 0x4cac50: 0 -> (3, 4), 1 -> (3, 1), 2 -> (1, 0), 3 -> (2, 0) */
    ~CStateLoadGame() override;                    /* 0x4cad70 (deleting: 0x4cad50) */
    bool Run() override;                           /* 0x4caff0 */
    bool HandleEvent(const CEvn_Event *ev) override; /* 0x4cadc0 */
    void Open();                                   /* 0x4cb060 */
    static CGameState *CC_CDECL Create(int param); /* 0x4cab50 */
};
}
S4R_STATE_HOOKS(CStateLoadGame)

/* the save list (globals at 0x7B65F0..0x7B660C and the table at 0x7B6618) */
namespace game::savegame {
struct SaveEntry {    /* 0x30 bytes */
    MsvcString file;  /* "<name>.exe" as found in Save\ */
    MsvcString name;  /* the file name up to ".exe": what the list shows and what is loaded */
    MsvcString text;  /* the text stored in the save's header */
};
}
void CC_CDECL     S4R_BuildSaveList(int saveType, int subType, int unused);                     /* 0x4cb080 */
void CC_CDECL     S4R_FreeSaveList();                                                           /* 0x4cb520 */
void CC_THISCALL  S4R_SaveEntry_dtor(SaveEntry *self);                                          /* 0x4cb560 */
bool CC_CDECL     S4R_ReadSaveHeader(const char *path, int saveType, int unused, MsvcString *text); /* 0x4cb600 */
void CC_CDECL     S4R_ReadSaveSettings(MsvcString *path, CGameSettings *gs, void *header);                 /* 0x4e69f0: settings from a save header */
bool CC_CDECL     S4R_LoadSave(MsvcString name);                                                /* 0x4d5c50: the loader, destroys name */
bool CC_CDECL     S4R_LoadTypeDialogProc(int event, int ctrl, int param);                       /* 0x53c680, dialog 5 */
void CC_CDECL     S4R_InitLoadTypeDialog();                                                     /* 0x53c650 */
bool CC_CDECL     S4R_LoadGameDialogProc(int event, int ctrl, int param);                       /* 0x53c070, dialog 6 */
void CC_CDECL     S4R_InitLoadGameDialog();                                                     /* 0x53c040 */
void CC_CDECL     S4R_SelectSaveRow(int row);                                                   /* 0x55e480: in-game save dialog */
void CC_CDECL     S4R_UpdateSaveListRows();                                                     /* 0x53bd70 */

#endif
