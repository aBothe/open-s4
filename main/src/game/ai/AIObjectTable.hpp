/* game/ai/AIObjectTable.hpp - the AI's object table by id (0x738A4C, a pointer per id; id 0 is none). The packed position
   of an object is the dword at its +0x18 (x in the low word, y in the high word). Original: 0x5082E0 (cdecl, one id).
   Namespace game::ai. */
#ifndef S4R_AIOBJECTTABLE_HPP
#define S4R_AIOBJECTTABLE_HPP

#include "msvc6.h"

namespace game::ai {
/* 0x5082E0: the packed position (+0x18) of the object with the given id; no check of the id or the pointer */
uint32_t ObjectPackedPosition(uint32_t id);
}

/* hook entry point (cdecl; the rebuilt code of AIObjectTable.cpp) */
uint32_t CC_CDECL S4R_AIObjectTable_PackedPosition(uint32_t id); /* 0x5082E0 */

#endif
