/**
 * @file CPlayerManager.cpp
 * @brief CPlayerManager (namespace game)
 * @details
 *   CPlayerManager (CPlayerManager.hpp), the save part of the player table (vtable 0x5E8D00): Load (0x4F1430, slot 0) and
 *   Save (0x4F14B0, slot 1). The reset of a player's lists (0x4B8A30, CPlayerGameData) stays original and is called
 *   through its address. Checked: the build and checkrets only; not run in game.
 */

/* game/CPlayerManager.cpp - CPlayerManager: Load (0x4F1430, slot 0) and Save (0x4F14B0, slot 1). */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "StoreVtable.hpp"
#include "game/CPlayerManager.hpp"
#include "game/SPlayerBlock.hpp"

namespace {

/* 0x5D78D8: an array of five pointers, one per race (index = CPlayerInfo::race); each points at a table of dwords */
const uintptr_t kRaceSeedTables = EXE_ADDRESS(0x005D78D8);

} /* namespace */

/* 0x004F0E40 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
void game::CPlayerManager::SetVtableOnly()
{
    StoreVtable(reinterpret_cast<void *>(game::CPlayerManager::kInstance), reinterpret_cast<const void *>(game::CPlayerManager::kVtable));
}

void CC_CDECL S4R_CPlayerManager_SetVtableOnly()
{
    game::CPlayerManager::SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

/* The stream's virtual functions (CMemStream, see CPlayerGameData.cpp): slot 1 reads a dword between two bounds, slot 2 reads
   a dword, slot 5 writes a dword. */
#include "io/stream/CMemStream.hpp"

#define STREAM_READ_INDEX(stream, min, max) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->ReadIndex((min), (max)))
#define STREAM_READ_DWORD(stream) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->ReadDword())
#define STREAM_WRITE_DWORD(stream, value) \
    (reinterpret_cast<io::stream::CMemStream *>(stream)->WriteDword((value)))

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
        GameData(player).ResetSlotList(player);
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

/* 0x4F1420 (cdecl, no arguments; ret 0): clears the two flags. eax is 0 at the ret and the caller does not read it. */
void CPlayerManager::ResetFlags()
{
    ResetDone() = 0;
    QueryDone() = 0;
}

/* 0x4B6E20 (cdecl, no arguments; ret 0): the count is read once, then InitPlayerBlock runs for players 1 to count
   (signed compare, as the listing's jle). */
void CPlayerManager::InitPlayerBlocks()
{
    const int count = NumPlayers();
    for (int player = 1; player <= count; ++player)
        InitPlayerBlock(player);
}

/* 0x4B6D90 (cdecl, one argument: the player; ret 0). The player must be 1 to NumPlayers (unsigned compare, as the listing's jae).
 * The table of the player's race is one of five pointers at kRaceSeedTables; its dwords 2 to 9 are the seeds of seqA. */
void CPlayerManager::InitPlayerBlock(int player)
{
    if (static_cast<uint32_t>(player - 1) >= static_cast<uint32_t>(NumPlayers()))
        return;
    game::SPlayerBlock &block = GameData(player).keyBlock;
    block.Init();
    block.word00 |= 1;
    const uint32_t race = static_cast<uint32_t>(Info(player).race);
    if (race >= 5)
        return;
    const uint32_t *const *const raceTables = reinterpret_cast<const uint32_t *const *>(kRaceSeedTables);
    const uint32_t *const seeds = raceTables[race];
    uint32_t key = 0x93476345u;
    for (int k = 0; k < 8; ++k) {
        int32_t seed = static_cast<int32_t>(seeds[2 + k]);
        if (seed < 1)
            seed = 1;
        else if (seed > 1000)
            seed = 1000;
        block.seqA[k] = key ^ static_cast<uint32_t>(seed);
        key -= 0x6CB89CBBu;
    }
}

/* 0x4F13F0 (cdecl, no arguments; ret 0; bool in al): the checks in the order of the listing. */
bool CPlayerManager::Query()
{
    if (ResetDone() == 0)
        return false;
    if (QueryDone() != 0)
        return false;
    if (LocalPlayer() == 0)
        return false;
    QueryDone() = 1;
    return true;
}

/* 0x4F11C0 (cdecl, no arguments; ret 0). The game data reset is CPlayerGameData::Reset (0x4B88C0, rebuilt) on each record. The loop body runs for i = 0 to 8 (the listing stops when the CPlayerInfo pointer reaches
   0x7D1B60, which is nine records); record 0 is reset too, as in the original. */
void CPlayerManager::ResetPlayers()
{
    ResetFlags();
    Field2078() = 0;
    NumPlayers() = 0;
    LocalPlayer() = 0;
    for (int i = 0; i < 9; ++i) {
        Info(i).Reset();
        GameData(i).Reset();
    }
    QueryDone() = 0;
    ResetDone() = 1;
}

} /* namespace game */

/* 0x4F11C0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_CPlayerManager_ResetPlayers()
{
    game::CPlayerManager::ResetPlayers();
    S4R_NO_TAIL_JUMP();
}

/* 0x4F13F0 (cdecl, no arguments; ret 0; bool in al) */
bool CC_CDECL S4R_CPlayerManager_Query()
{
    const bool r = game::CPlayerManager::Query();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4F1420 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_CPlayerManager_ResetFlags()
{
    game::CPlayerManager::ResetFlags();
    S4R_NO_TAIL_JUMP();
}

/* 0x4B6E20 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_CPlayerManager_InitPlayerBlocks()
{
    game::CPlayerManager::InitPlayerBlocks();
    S4R_NO_TAIL_JUMP();
}

/* 0x4B6D90 (cdecl, one argument: the player; ret 0) */
void CC_CDECL S4R_CPlayerManager_InitPlayerBlock(int player)
{
    game::CPlayerManager::InitPlayerBlock(player);
    S4R_NO_TAIL_JUMP();
}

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
