/* game/cheats/CHJBMgr.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CHJBMGR_HPP
#define S4R_CHJBMGR_HPP

#include "msvc6.h"
#include "resources/CGfxManager.hpp"

/* CHJBMgr.cpp */

/* CHJBMgr (RTTI, vtable 0x5C7580; the original's object at 0x72C408, *0x629BCC): the "HJB" cheat of the game. One
   player may ask the others for it with the chat command "!hjb"; when everyone agrees it is switched on
   (the player in 0x72C41C). Which players may use cheats at all is decided by Validate: the game's data
   file HJB2001.dat must be present and have the right checksum. Slots 0..6 of its vtable are the functions
   below, in this order (vtable 0x5C7580 of the original). */
namespace game::cheats {
class CHJBMgr final {
public:
    CHJBMgr();                               /* 0x44e0d0 */

    static CHJBMgr *Current() { return &Instance(); }                          /* 0x629BCC (g_pCheats) */
    static CHJBMgr &Instance() { return *reinterpret_cast<CHJBMgr *>(s_storage); } /* 0x72C408 */
    /* the cheat code table's "enabled" override (0x629BC0): 1 / -1 after Validate, 0 off; -1 asks the table (ChatCheats.cpp) */
    static inline int s_cheatsAllowed = -1; /* 0x00629BC0 */
    static int &CheatsAllowed() { return s_cheatsAllowed; }
    /* the cached answer of Enabled() (0x629BC4): -1 not yet asked, else 0 / 1 */
    static inline int s_enabledCache = -1; /* 0x00629BC4 */
    static int &EnabledCache() { return s_enabledCache; }
    /* -1 after Reset, 0 after Activate (0x629BC8) */
    static inline int s_resetFlag = -1; /* 0x00629BC8 */
    static int &ResetFlag() { return s_resetFlag; }
    /* the player the cheat is on for, 0 none (0x72C41C) */
    static inline int s_activePlayer = 0; /* 0x0072C41C */
    static int &ActivePlayer() { return s_activePlayer; }
    /* set to 1 when the cheat's graphics file 0x19 loaded (0xA329F5) */
    int         asker;     /* +0x04: the player who asked, 0 none */
    uint8_t     votes[9];  /* +0x08: the answers of players 1..8 (index 0 unused) */

    virtual bool Enabled();                  /* slot 0, 0x44de10: the GUI graphics of the cheat load (cached) */
    virtual bool IsCommand(const char *text); /* slot 1, 0x44de60 (ret 4): the text is "!hjb" */
    virtual bool IsSecretName(const msvc6::MsvcWString *name); /* slot 2, 0x44de90 (ret 4): the player's name is the cheat's name */
    virtual void Ask(int player);            /* slot 3, 0x44df70 (ret 4): the player asks the others */
    virtual void Answer(int player, bool yes); /* slot 4, 0x44dfd0 (ret 8): a player's answer */
    virtual void Reset();                    /* slot 5, 0x44e0b0 */
    virtual bool Validate();                 /* slot 6, 0x44e100: sets *0x629BC0 to 1 or -1 (0: off) */
    void Activate(int player);               /* 0x44e130 (ret 4) */
    bool CheckDataFile();                    /* 0x44e160: HJB2001.dat present with the right checksum */

private:
    alignas(4) static inline uint8_t s_storage[0x14] = {}; /* the one object */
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
