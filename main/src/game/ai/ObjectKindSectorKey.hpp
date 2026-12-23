/* game/ai/ObjectKindSectorKey.hpp - the object lookup 0x508520 (cdecl, three arguments: the id, a pointer for the kind and a
   pointer for the key; plain ret). It reads the object of the id from the object table (0x738A4C, one pointer per id), its kind
   nibble (the low 4 bits of +0x14), and the cell of the object (ObjectBase::CellIndex, 0x472930). The cell's word of table A
   (the pointer 0x9A4124, one word per cell) selects a 20-byte record at 0x9040FC; the key is the low word of that record's
   first dword (the sector key of the cell). No check of the object or of the record, as the original. Namespace game::ai. */
#ifndef S4R_GAME_AI_OBJECTKINDSECTORKEY_HPP
#define S4R_GAME_AI_OBJECTKINDSECTORKEY_HPP

#include "msvc6.h"

namespace game::ai {
/* 0x508520 (cdecl, three arguments: the id, the kind pointer, the key pointer; ret 0): *kind = the kind nibble of the object,
   *key = the low word of the cell's tile record (see above). Both are stored as dwords. */
void ObjectKindAndSectorKey(uint32_t id, uint32_t *kind, uint32_t *key);
}

/* the hook entry of 0x508520 (cdecl, three arguments; ret 0) */
void CC_CDECL S4R_ObjectKindSectorKey_508520(uint32_t id, uint32_t *kind, uint32_t *key);

#endif
