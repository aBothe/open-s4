/*
 * ObjectKindSectorKey.cpp - game::ai::ObjectKindAndSectorKey, the object lookup 0x508520 (cdecl; ret 0).
 */
#include "game/map/TileRecord.hpp"
#include "game/map/CTiling.hpp"
#include "game/simulation/CObjectList.hpp"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/ai/ObjectKindSectorKey.hpp"

/* 0x508520 (cdecl, three arguments: the id, the kind pointer, the key pointer; ret 0). The kind nibble is read before the cell
   call (the flags are read first in the original). The tile word is a uint16 per cell; the record is 20 bytes at 0x9040FC and its
   first dword is read in full, then masked to its low word. */
void game::ai::ObjectKindAndSectorKey(uint32_t id, uint32_t *kind, uint32_t *key)
{
    game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[id];
    const uint32_t kindNibble = static_cast<uint32_t>(obj->FlagClass());
    const uint32_t cell = obj->CellIndex();
    const uint16_t *const cellTiles = game::map::CTiling::TileIdGrid(0);
    const uint32_t tile = cellTiles[cell];
    const game::map::TileRecord &record = game::map::TileRecord::At(tile);
    *kind = kindNibble;
    *key = record.Sector();
}

/* the hook entry of 0x508520 (cdecl, three arguments; ret 0) */
void CC_CDECL S4R_ObjectKindSectorKey_508520(uint32_t id, uint32_t *kind, uint32_t *key)
{
    game::ai::ObjectKindAndSectorKey(id, kind, key);
    S4R_NO_TAIL_JUMP();
}
