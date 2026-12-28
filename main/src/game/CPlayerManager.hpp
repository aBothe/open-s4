/* game/CPlayerManager.hpp - CPlayerManager (RTTI, vtable 0x5E8D00): the save part of the player table. Its object is the
 * global at 0x7D19AC (CPlayerInfo.hpp); it has no data of its own. The state is in globals:
 *   0x7D207C  the number of players (count; the game's g_numPlayers)
 *   0x7D2080  the local player's index (LocalPlayer())
 *   0x7D19B0  CPlayerInfo records, stride 0x30 (record 1 at 0x7D19E0)
 *   0x7D1B60  CPlayerGameData records, stride 0x90 (record 1 at 0x7D1BF0)
 * Records are 1-based: record 0 is not saved.
 *
 * Vtable: slots 0 and 1 are Load and Save (stdcall, the object and the stream as two arguments; ret 8). The object
 * argument is not used: the manager is the global at 0x7D19AC. Save and Load use the stream's virtual slots (see
 * CPlayerGameData.cpp): slot 1 reads a dword between two bounds, slot 2 reads a dword, slot 5 writes a dword.
 * Namespace game. */
#ifndef S4R_CPLAYERMANAGER_HPP
#define S4R_CPLAYERMANAGER_HPP

#include "msvc6.h"
#include "game/CPlayerGameData.hpp"
#include "game/info/CPlayerInfo.hpp"

/* hook thunk of game::CPlayerManager::SetVtableOnly (0x004F0E40) */
void CC_CDECL S4R_CPlayerManager_SetVtableOnly();
/* hook thunks of the reset, the query and the flag clear (CPlayerManager.cpp) */
void CC_CDECL S4R_CPlayerManager_ResetPlayers();  /* 0x4F11C0 (cdecl, no arguments; ret 0) */
bool CC_CDECL S4R_CPlayerManager_Query();         /* 0x4F13F0 (cdecl, no arguments; ret 0; bool in al) */
void CC_CDECL S4R_CPlayerManager_ResetFlags();    /* 0x4F1420 (cdecl, no arguments; ret 0) */
/* hook thunk of the per-player block init loop (CPlayerManager.cpp) */
void CC_CDECL S4R_CPlayerManager_InitPlayerBlocks(); /* 0x4B6E20 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_CPlayerManager_InitPlayerBlock(int player); /* 0x4B6D90 (cdecl, one argument: the player; ret 0) */

namespace game {

#define VTBL_CPlayerManager  ((const void *)EXE_ADDRESS(0x005E8D00))

class CPlayerManager {
public:
    static inline const uint32_t kVtable = EXE_ADDRESS(0x005E8D00); /* stored at +0x00 of the object */
    static inline const uint32_t kInstance = EXE_ADDRESS(0x007D19AC); /* the global object (the store at 0x004F0E40 writes its vptr) */
    /* 0x7D19AC: the 0x8C bytes of the player data that a save's PLAYERS chunk holds (the global object's address) */
    static void *SaveData() { return reinterpret_cast<void *>(kInstance); }

    /* 0x004F0E40 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
    static void SetVtableOnly();
    /* the player count (0x7D207C) and the local player (0x7D2080): the globals, read and written in place */
    static int &NumPlayers() { return *reinterpret_cast<int *>(EXE_ADDRESS(0x007D207C)); }
    static int &LocalPlayer() { return *reinterpret_cast<int *>(EXE_ADDRESS(0x007D2080)); }

    /* the record of player i (1 to NumPlayers): CPlayerInfo at 0x7D19B0 + 0x30 * i */
    static info::CPlayerInfo &Info(int player)
    {
        return *reinterpret_cast<info::CPlayerInfo *>(EXE_ADDRESS(0x007D19B0) + 0x30 * player);
    }

    /* the team of player i, the global table at 0x8076DC (0 when the player is not active); players with the same team
       are allied */
    static int &Team(int player) { return reinterpret_cast<int *>(EXE_ADDRESS(0x008076DC))[player]; }

    /* the flags of the reset (the names are guessed from the code): 0x7D2070 is set to 1 at the end of ResetPlayers and
       cleared by ResetFlags; 0x7D2074 is cleared by ResetPlayers and ResetFlags and set by Query; 0x7D2078 is only
       cleared by ResetPlayers (its use is not known) */
    static int &ResetDone() { return *reinterpret_cast<int *>(EXE_ADDRESS(0x007D2070)); }
    static int &QueryDone() { return *reinterpret_cast<int *>(EXE_ADDRESS(0x007D2074)); }
    static int &Field2078() { return *reinterpret_cast<int *>(EXE_ADDRESS(0x007D2078)); }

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

    /* the saved game data of player i: CPlayerGameData at 0x7D1B60 + 0x90 * i (the size of the record is not known, so
       the stride is kept as bytes) */
    static CPlayerGameData &GameData(int player)
    {
        return *reinterpret_cast<CPlayerGameData *>(EXE_ADDRESS(0x007D1B60) + 0x90 * player);
    }

    /* 0x4F1430 (slot 0, stdcall, ret 8): the count (slot 1 of the stream, between 0 and 0xC), the local player (slot 2),
       then for each player: the game data's Load and the reset of its lists (0x4B8A30, not rebuilt: called as an
       original), then for each player the CPlayerInfo Load. */
    void Load(void *stream);

    /* 0x4F14B0 (slot 1, stdcall, ret 8): the count and the local player (slot 5 of the stream), then the game data's
       Save for each player, then the CPlayerInfo Save for each player. */
    void Save(void *stream);
};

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
