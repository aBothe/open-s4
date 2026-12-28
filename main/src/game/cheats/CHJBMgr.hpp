/* game/cheats/CHJBMgr.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CHJBMGR_HPP
#define S4R_CHJBMGR_HPP

#include "msvc6.h"
#include "WrapperTrace.hpp"
#include "resources/CGfxManager.hpp"

/* CHJBMgr.cpp */

/* CHJBMgr (RTTI, vtable 0x5C7580; the object at 0x72C408, *0x629BCC): the "HJB" cheat of the game. One
   player may ask the others for it with the chat command "!hjb"; when everyone agrees it is switched on
   (the player in 0x72C41C). Which players may use cheats at all is decided by Validate: the game's data
   file HJB2001.dat must be present and have the right checksum. Slots 0..6 of its vtable are the functions
   below, in this order. */
namespace game::cheats {
class CHJBMgr {
public:
    static CHJBMgr *&Current() { return GAME_VAR(CHJBMgr *, EXE_ADDRESS(0x00629BCC)); } /* the pointer at 0x629BCC (g_pCheats) */
    static CHJBMgr &Instance() { return GAME_VAR(CHJBMgr, EXE_ADDRESS(0x0072C408)); } /* the object at 0x72C408 */
    /* the cheat code table's "enabled" override (0x629BC0): 1 / -1 after Validate, 0 off; -1 asks the table (ChatCheats.cpp) */
    static int &CheatsAllowed() { return GAME_VAR(int, EXE_ADDRESS(0x00629BC0)); }
    /* the cached answer of Enabled() (0x629BC4): -1 not yet asked, else 0 / 1 */
    static int &EnabledCache() { return GAME_VAR(int, EXE_ADDRESS(0x00629BC4)); }
    /* -1 after Reset, 0 after Activate (0x629BC8) */
    static int &ResetFlag() { return GAME_VAR(int, EXE_ADDRESS(0x00629BC8)); }
    /* the player the cheat is on for, 0 none (0x72C41C) */
    static int &ActivePlayer() { return GAME_VAR(int, EXE_ADDRESS(0x0072C41C)); }
    /* set to 1 when the cheat's graphics file 0x19 loaded (0xA329F5) */
    const void *vtable;    /* +0x00 */
    int         asker;     /* +0x04: the player who asked, 0 none */
    uint8_t     votes[9];  /* +0x08: the answers of players 1..8 (index 0 unused) */

    bool Enabled();                          /* slot 0, 0x44de10: the GUI graphics of the cheat load (cached) */
    bool IsCommand(const char *text);        /* slot 1, 0x44de60 (ret 4): the text is "!hjb" */
    bool IsSecretName(const msvc6::MsvcWString *n); /* slot 2, 0x44de90 (ret 4): the player's name is the cheat's name */
    __attribute__((noinline)) void Ask(int player);                    /* slot 3, 0x44df70 (ret 4): the player asks the others */
    __attribute__((noinline)) void Answer(int player, bool yes);       /* slot 4, 0x44dfd0 (ret 8): a player's answer */
    /* vtable slot 3 (Ask; thiscall, one argument; the caller reads no result) */
    void CallAsk(uint32_t player)
    {
        S4R_COUNT_WRAPPER(CHJBMgr_Ask);
        if (S4R_WRAPPER_VIRTUAL(CHJBMgr_Ask))
            reinterpret_cast<void (CC_THISCALL *)(void *, uint32_t)>(VFUNC(this, 3))(this, player);
        else
            Ask(static_cast<int>(player));
    }
    /* vtable slot 4 (Answer; thiscall, two arguments; the caller reads no result) */
    void CallAnswer(uint32_t player, uint32_t yes)
    {
        S4R_COUNT_WRAPPER(CHJBMgr_Answer);
        if (S4R_WRAPPER_VIRTUAL(CHJBMgr_Answer))
            reinterpret_cast<void (CC_THISCALL *)(void *, uint32_t, uint32_t)>(VFUNC(this, 4))(this, player, yes);
        else
            Answer(static_cast<int>(player), yes != 0);
    }
    void Reset();                            /* slot 5, 0x44e0b0 */
    bool Validate();                         /* slot 6, 0x44e100: sets *0x629BC0 to 1 or -1 (0: off) */
    void Activate(int player);               /* 0x44e130 (ret 4) */
    bool CheckDataFile();                    /* 0x44e160: HJB2001.dat present with the right checksum */
    CHJBMgr *Construct();                    /* 0x44e0d0 */
};
}

bool CC_THISCALL S4R_CHJBMgr_Enabled(game::cheats::CHJBMgr *self);
bool CC_THISCALL S4R_CHJBMgr_IsCommand(game::cheats::CHJBMgr *self, const char *text);
bool CC_THISCALL S4R_CHJBMgr_IsSecretName(game::cheats::CHJBMgr *self, const msvc6::MsvcWString *name);
void CC_THISCALL S4R_CHJBMgr_Ask(game::cheats::CHJBMgr *self, int player);
void CC_THISCALL S4R_CHJBMgr_Answer(game::cheats::CHJBMgr *self, int player, int yes);
void CC_THISCALL S4R_CHJBMgr_Reset(game::cheats::CHJBMgr *self);
bool CC_THISCALL S4R_CHJBMgr_Validate(game::cheats::CHJBMgr *self);
void CC_THISCALL S4R_CHJBMgr_Activate(game::cheats::CHJBMgr *self, int player);
bool CC_THISCALL S4R_CHJBMgr_CheckDataFile(game::cheats::CHJBMgr *self);
game::cheats::CHJBMgr *CC_THISCALL S4R_CHJBMgr_Construct(game::cheats::CHJBMgr *self);
game::cheats::CHJBMgr *CC_CDECL S4R_CHJBMgr_StaticInit(); /* 0x44E3C0: the constructor on the object at 0x72C408, entered by a jump */

#endif
