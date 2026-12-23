/*
 * ObjectKindSectorKey.cpp - game::ai::ObjectKindAndSectorKey, the object lookup 0x508520 (cdecl; ret 0).
 */
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/ai/ObjectKindSectorKey.hpp"

/* 0x508520 (cdecl, three arguments: the id, the kind pointer, the key pointer; ret 0). The kind nibble is read before the cell
   call (the flags are read first in the original). The tile word is a uint16 per cell; the record is 20 bytes at 0x9040FC and its
   first dword is read in full, then masked to its low word. */
void game::ai::ObjectKindAndSectorKey(uint32_t id, uint32_t *kind, uint32_t *key)
{
    game::simulation::ObjectBase *const obj = reinterpret_cast<game::simulation::ObjectBase *const *>(static_cast<uintptr_t>(0x00738A4Cu))[id];
    const uint32_t kindNibble = obj->FlagClass();
    const uint32_t cell = obj->CellIndex();
    const uint16_t *const cellTiles = *reinterpret_cast<const uint16_t *const *>(static_cast<uintptr_t>(0x009A4124u));
    const uint32_t tile = cellTiles[cell];
    const uint32_t record = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(0x009040FCu) + 20u * tile);
    *kind = kindNibble;
    *key = record & 0xFFFFu;
}

/* the hook entry of 0x508520 (cdecl, three arguments; ret 0) */
void CC_CDECL S4R_ObjectKindSectorKey_508520(uint32_t id, uint32_t *kind, uint32_t *key)
{
    game::ai::ObjectKindAndSectorKey(id, kind, key);
    S4R_NO_TAIL_JUMP();
}
