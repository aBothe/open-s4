/**
 * @file CPlayerManager.cpp
 * @brief CPlayerManager (namespace game)
 * @details
 *   CPlayerManager (CPlayerManager.hpp), the save part of the player table (vtable 0x5E8D00): Load (0x4F1430, slot 0) and
 *   Save (0x4F14B0, slot 1). The reset of a player's lists (0x4B8A30, CPlayerGameData) stays original and is called
 *   through its address. Checked: the build and checkrets only; not run in game.
 */

/* game/CPlayerManager.cpp - CPlayerManager: Load (0x4F1430, slot 0) and Save (0x4F14B0, slot 1). */
#include "s4.h"
#include "game/CPlayerManager.hpp"

/* The stream's virtual functions (CMemStream, see CPlayerGameData.cpp): slot 1 reads a dword between two bounds, slot 2 reads
   a dword, slot 5 writes a dword. */
#define STREAM_READ_INDEX(stream, min, max) \
    (((uint32_t (CC_STDCALL *)(void *, uint32_t, uint32_t))VFUNC((stream), 1))((stream), (min), (max)))
#define STREAM_READ_DWORD(stream) \
    (((uint32_t (CC_STDCALL *)(void *))VFUNC((stream), 2))((stream)))
#define STREAM_WRITE_DWORD(stream, value) \
    (((void (CC_STDCALL *)(void *, uint32_t))VFUNC((stream), 5))((stream), (value)))

/* 0x4B8A30: CPlayerGameData's list reset for one player (thiscall, the record in ecx, the player as one argument; ret 4).
   Not rebuilt yet: it unlinks and frees the record's list nodes and asks the eco sector manager for the slots of the player. */
typedef void (CC_THISCALL *ResetPlayerListsFn)(game::CPlayerGameData *record, int player);
#define RESET_PLAYER_LISTS ((ResetPlayerListsFn)0x004B8A30)

namespace game {

/* 0x4F1430 (slot 0): the count is read between 0 and 0xC (slot 1), the local player is a dword (slot 2). For each player
   the game data is loaded first, then its lists are reset; then the CPlayerInfo records follow. The object argument is
   the global manager and is not used. */
void CPlayerManager::Load(void *stream)
{
    NumPlayers() = (int)STREAM_READ_INDEX(stream, 0, 0xC);
    LocalPlayer() = (int)STREAM_READ_DWORD(stream);
    for (int player = 1; player <= NumPlayers(); ++player) {
        GameData(player).Load(stream);
        RESET_PLAYER_LISTS(&GameData(player), player);
    }
    for (int player = 1; player <= NumPlayers(); ++player)
        Info(player).Load(stream);
}

/* 0x4F14B0 (slot 1): the count and the local player are written as dwords (slot 5), then the game data of each player,
   then the CPlayerInfo of each player. */
void CPlayerManager::Save(void *stream)
{
    STREAM_WRITE_DWORD(stream, (uint32_t)NumPlayers());
    STREAM_WRITE_DWORD(stream, (uint32_t)LocalPlayer());
    for (int player = 1; player <= NumPlayers(); ++player)
        GameData(player).Save(stream);
    for (int player = 1; player <= NumPlayers(); ++player)
        Info(player).Save(stream);
}

} /* namespace game */

/* 0x4F1430 (slot 0) */
void CC_STDCALL S4R_CPlayerManager_Load(game::CPlayerManager *self, void *stream)
{
    self->Load(stream);
}

/* 0x4F14B0 (slot 1) */
void CC_STDCALL S4R_CPlayerManager_Save(game::CPlayerManager *self, void *stream)
{
    self->Save(stream);
}
