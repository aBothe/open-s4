/* game/CPlayerManager.hpp - CPlayerManager (RTTI, vtable 0x5E8D00): the save part of the player table. Its object is the
 * one object of the player table (0x7D19AC in the exe, up to 0x7D2084; a variable of the rebuild now, engine/MovedGlobals.cpp):
 * the vptr, nine CPlayerInfo records, nine CPlayerGameData records, the reset flags and the two counts.
 * Records are 1-based: record 0 is not saved.
 *
 * Virtual slots 0 and 1 are Load and Save (stdcall, the object and the stream as two arguments; ret 8); no destructor
 * slot. The object argument is not used: there is one manager. Save and Load use the stream's virtual slots (see
 * CPlayerGameData.cpp): slot 1 reads a dword between two bounds, slot 2 reads a dword, slot 5 writes a dword.
 * Namespace game. */
#ifndef S4R_CPLAYERMANAGER_HPP
#define S4R_CPLAYERMANAGER_HPP

#include "game/PlayerTeams.hpp"
#include "msvc6.h"
#include "game/CPlayerGameData.hpp"
#include "game/info/CPlayerInfo.hpp"

/* hook thunk of game::CPlayerManager::ConstructInstance (0x004F0E40) */
void CC_CDECL S4R_CPlayerManager_SetVtableOnly();
/* hook thunks of the reset, the query and the flag clear (CPlayerManager.cpp) */
void CC_CDECL S4R_CPlayerManager_ResetPlayers();  /* 0x4F11C0 (cdecl, no arguments; ret 0) */
bool CC_CDECL S4R_CPlayerManager_Query();         /* 0x4F13F0 (cdecl, no arguments; ret 0; bool in al) */
void CC_CDECL S4R_CPlayerManager_ResetFlags();    /* 0x4F1420 (cdecl, no arguments; ret 0) */
/* hook thunk of the per-player block init loop (CPlayerManager.cpp) */
void CC_CDECL S4R_CPlayerManager_InitPlayerBlocks(); /* 0x4B6E20 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_CPlayerManager_InitPlayerBlock(int player); /* 0x4B6D90 (cdecl, one argument: the player; ret 0) */

namespace game {

class CPlayerManager final {
public:
    /* sets only the vptr: the records are built and destroyed by their own start-up code, not by the manager */
    CPlayerManager() {}
    ~CPlayerManager() {}
    static CPlayerManager &Instance() { return Stored(); }
    /* the object, as a save's PLAYERS chunk (0x8C) reads and writes it through its virtuals */
    static void *SaveData() { return &Stored(); }

    /* 0x004F0E40 (cdecl, no arguments; ret 0): the start-up construction of the global object; it only sets the vptr */
    static void ConstructInstance();
    /* the player count and the local player */
    static int &NumPlayers() { return Stored().numPlayers; }
    static int &LocalPlayer() { return Stored().localPlayer; }

    /* the record of player i (1 to NumPlayers) */
    static info::CPlayerInfo &Info(int player) { return Stored().players[player]; }

    /* the team of player i, the global table at 0x8076DC (0 when the player is not active); players with the same team
       are allied */
    static int &Team(int player) { return ::game::PlayerTeams::State().team[player]; }

    /* the flags of the reset (the names are guessed from the code): ResetDone is set to 1 at the end of ResetPlayers and
       cleared by ResetFlags; QueryDone is cleared by ResetPlayers and ResetFlags and set by Query; Field2078 is only
       cleared by ResetPlayers (its use is not known) */
    static int &ResetDone() { return Stored().resetDone; }
    static int &QueryDone() { return Stored().queryDone; }
    static int &Field2078() { return Stored().field2078; }

    /* 0x4F11C0 (cdecl, no arguments; ret 0): calls ResetFlags, clears Field2078, NumPlayers and LocalPlayer, then for each
       of the nine records (i = 0 to 8) the CPlayerInfo reset (CPlayerInfo::Reset, rebuilt) and the game data's reset
       (0x4B88C0, not rebuilt: called as an original, thiscall, no arguments); last, QueryDone = 0 and ResetDone = 1. */
    static void ResetPlayers();
    /* 0x4F13F0 (cdecl, no arguments; ret 0; returns bool in al): false when ResetDone is 0, when QueryDone is set or when
       LocalPlayer is 0; otherwise sets QueryDone and returns true. */
    static bool Query();
    /* 0x4F1420 (cdecl, no arguments; ret 0): clears ResetDone and QueryDone. */
    static void ResetFlags();

    /* 0x4B6E20 (cdecl, no arguments; ret 0): for each player i = 1 to NumPlayers (the count is read once), calls
       InitPlayerBlock(i). */
    static void InitPlayerBlocks();

    /* 0x4B6D90 (cdecl, one argument: the player; ret 0): for a player from 1 to NumPlayers, resets keyBlock of GameData(player)
       (SPlayerBlock::Init), sets bit 0 of its first dword, and fills its seqA keys: each key is the step sequence of Init
       (0x93476345, minus 0x6CB89CBB per entry) XOR the value of the race's table (the pointer at 0x5D78D8 + 4 * race, dwords
       2 to 9), clamped to 1..1000. The race is Info(player).race; when it is 5 or more, the seqA keys are not written and the
       block keeps the Init values with bit 0 set. The table of the race is not named (its meaning is not known). */
    static void InitPlayerBlock(int player);

    /* the saved game data of player i */
    static CPlayerGameData &GameData(int player) { return Stored().gameData[player]; }

    /* 0x4F1430 (slot 0, stdcall, ret 8): the count (slot 1 of the stream, between 0 and 0xC), the local player (slot 2),
       then for each player: the game data's Load and the reset of its lists (0x4B8A30, not rebuilt: called as an
       original), then for each player the CPlayerInfo Load. */
    virtual void CC_STDCALL Load(void *stream);

    /* 0x4F14B0 (slot 1, stdcall, ret 8): the count and the local player (slot 5 of the stream), then the game data's
       Save for each player, then the CPlayerInfo Save for each player. */
    virtual void CC_STDCALL Save(void *stream);

    /* in unions so that the manager's constructor leaves them alone */
    union { info::CPlayerInfo players[9]; }; /* +0x004 */
    union { CPlayerGameData gameData[9]; };  /* +0x1B4 */
    int               resetDone;
    int               queryDone;
    int               field2078;
    int               numPlayers;
    int               localPlayer;

private:
    static CPlayerManager &Stored() { return *reinterpret_cast<CPlayerManager *>(s_storage); }
    /* the one object as raw storage (zero at start, as the typed static was): a typed static would need a dynamic
       initialiser, which the DLL never runs */
    alignas(8) static uint8_t s_storage[0x6D8];
};

alignas(8) inline uint8_t CPlayerManager::s_storage[0x6D8];

static_assert(sizeof(CPlayerGameData) == 0x90, "CPlayerGameData is 0x90 bytes");
static_assert(offsetof(CPlayerManager, gameData) == 0x1B4, "CPlayerManager::gameData");
static_assert(offsetof(CPlayerManager, localPlayer) == 0x6D4, "CPlayerManager::localPlayer");
static_assert(sizeof(CPlayerManager) == 0x6D8, "CPlayerManager size (s_storage)");

} /* namespace game */

/* hook entry points (CPlayerManager.cpp) */
void CC_STDCALL S4R_CPlayerManager_Load(game::CPlayerManager *self, void *stream); /* 0x4F1430 (slot 0, ret 8) */
void CC_STDCALL S4R_CPlayerManager_Save(game::CPlayerManager *self, void *stream); /* 0x4F14B0 (slot 1, ret 8) */

/* 0x508F80 (cdecl, one argument, ret 0): the player's race */
inline int32_t CC_CDECL S4R_CPlayerManager_Race(uint32_t player)
{
    return game::CPlayerManager::Info(static_cast<int>(player)).race;
}

#endif
