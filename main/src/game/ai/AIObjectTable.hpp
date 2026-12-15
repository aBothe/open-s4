/* game/ai/AIObjectTable.hpp - the AI's object table by id (0x738A4C, a pointer per id; id 0 is none). The position
   of an object (MapPosition) is the dword at its +0x18 (x in the low word, y in the high word, whole cells). Original: 0x5082E0 (cdecl, one id).
   Namespace game::ai. */
#ifndef S4R_AIOBJECTTABLE_HPP
#define S4R_AIOBJECTTABLE_HPP

#include "msvc6.h"
#include "game/map/MapPosition.hpp"

namespace game::ai {
/* 0x5082C0: the word at +0xC of the object with the given id (its kind, as the callers read it) */
uint32_t ObjectWordC(uint32_t id);
/* 0x508940: 1 when the object's list (the pointer at +0x5C) has the byte 0x11 at +0xC, else 0 */
uint32_t ObjectListKindIs11(uint32_t id);
/* 0x5082E0: the position (+0x18) of the object with the given id; no check of the id or the pointer */
game::map::MapPosition ObjectPackedPosition(uint32_t id);
/* 0x508230: 0 when the id is not positive or the object is missing, else the dword at +4 of the object */
uint32_t ObjectDword4(int32_t id);
/* 0x5084C0 (cdecl, one id): the kind nibble of the object, the low 4 bits of its field14 (+0x14); no check of the id */
uint32_t ObjectKindNibble(uint32_t id);
/* 0x5089A0 (cdecl, one id): the word at +0x2A of the object when it is a building (kind 0x08), else 0 */
uint32_t BuildingWord2AOrZero(uint32_t id);
}

/* hook entry point (cdecl; the rebuilt code of AIObjectTable.cpp) */
uint32_t CC_CDECL S4R_AIObjectTable_WordC(uint32_t id);            /* 0x5082C0 */
uint32_t CC_CDECL S4R_AIObjectTable_ListKindIs11(uint32_t id);     /* 0x508940 */
uint32_t CC_CDECL S4R_AIObjectTable_PackedPosition(uint32_t id);   /* 0x5082E0 */
uint32_t CC_CDECL S4R_AIObjectTable_Dword4(int32_t id);            /* 0x508230 */
uint32_t CC_CDECL S4R_AIObjectTable_KindNibble(uint32_t id);      /* 0x5084C0 */
uint32_t CC_CDECL S4R_AIObjectTable_BuildingWord2A(uint32_t id);  /* 0x5089A0 */

uint32_t CC_CDECL S4R_AIObjectTable_Dword4C_508AB0(uint32_t id);  /* 0x508AB0 */
#endif
