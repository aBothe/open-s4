/* game/CHJBMgr.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CHJBMGR_HPP
#define S4R_CHJBMGR_HPP

#include "msvc6.h"

/* CHJBMgr.cpp */

/* CHJBMgr (RTTI, vtable 0x5C7580; the object at 0x72C408, *0x629BCC): the "HJB" cheat of the game. One
   player may ask the others for it with the chat command "!hjb"; when everyone agrees it is switched on
   (the player in 0x72C41C). Which players may use cheats at all is decided by Validate: the game's data
   file HJB2001.dat must be present and have the right checksum. Slots 0..6 of its vtable are the functions
   below, in this order. */
namespace game::simulation {
class CHJBMgr {
public:
    static CHJBMgr *&Current() { return GAME_VAR(CHJBMgr *, 0x00629BCC); } /* the pointer at 0x629BCC (g_pCheats) */
    static CHJBMgr &Instance() { return GAME_VAR(CHJBMgr, 0x0072C408); } /* the object at 0x72C408 */
    const void *vtable;    /* +0x00 */
    int         asker;     /* +0x04: the player who asked, 0 none */
    uint8_t     votes[9];  /* +0x08: the answers of players 1..8 (index 0 unused) */

    bool Enabled();                          /* slot 0, 0x44de10: the GUI graphics of the cheat load (cached) */
    bool IsCommand(const char *text);        /* slot 1, 0x44de60 (ret 4): the text is "!hjb" */
    bool IsSecretName(const msvc6::MsvcWString *n); /* slot 2, 0x44de90 (ret 4): the player's name is the cheat's name */
    void Ask(int player);                    /* slot 3, 0x44df70 (ret 4): the player asks the others */
    void Answer(int player, bool yes);       /* slot 4, 0x44dfd0 (ret 8): a player's answer */
    void Reset();                            /* slot 5, 0x44e0b0 */
    bool Validate();                         /* slot 6, 0x44e100: sets *0x629BC0 to 1 or -1 (0: off) */
    void Activate(int player);               /* 0x44e130 (ret 4) */
    bool CheckDataFile();                    /* 0x44e160: HJB2001.dat present with the right checksum */
    CHJBMgr *Construct();                    /* 0x44e0d0 */
};
}

bool CC_THISCALL S4R_CHJBMgr_Enabled(game::simulation::CHJBMgr *self);
bool CC_THISCALL S4R_CHJBMgr_IsCommand(game::simulation::CHJBMgr *self, const char *text);
bool CC_THISCALL S4R_CHJBMgr_IsSecretName(game::simulation::CHJBMgr *self, const msvc6::MsvcWString *name);
void CC_THISCALL S4R_CHJBMgr_Ask(game::simulation::CHJBMgr *self, int player);
void CC_THISCALL S4R_CHJBMgr_Answer(game::simulation::CHJBMgr *self, int player, int yes);
void CC_THISCALL S4R_CHJBMgr_Reset(game::simulation::CHJBMgr *self);
bool CC_THISCALL S4R_CHJBMgr_Validate(game::simulation::CHJBMgr *self);
void CC_THISCALL S4R_CHJBMgr_Activate(game::simulation::CHJBMgr *self, int player);
bool CC_THISCALL S4R_CHJBMgr_CheckDataFile(game::simulation::CHJBMgr *self);
game::simulation::CHJBMgr *CC_THISCALL S4R_CHJBMgr_Construct(game::simulation::CHJBMgr *self);

#endif
