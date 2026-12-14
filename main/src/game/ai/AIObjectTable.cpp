/**
 * @file AIObjectTable.cpp
 * @brief the AI's object table: the packed position of an object by id (namespace game::ai)
 * @details
 *   0x5082E0 (cdecl): the table at 0x738A4C holds a pointer per id; the packed position is the dword at +0x18 of the object.
 */

/*
 * AIObjectTable.cpp - the packed position reader of the AI's object table (AIObjectTable.hpp). A leaf: it reads the table
 * and the object, with no call and no check (the original has none either).
 */
#include "s4.h"
#include "game/ai/AIObjectTable.hpp"

namespace game::ai {

/* 0x5082E0 (cdecl) */
uint32_t ObjectPackedPosition(uint32_t id)
{
    const uint8_t *object = reinterpret_cast<const uint8_t *>(GAME_VAR(uint32_t, 0x00738A4C + id * 4));
    return *reinterpret_cast<const uint32_t *>(object + 0x18);
}

} /* namespace game::ai */

uint32_t CC_CDECL S4R_AIObjectTable_PackedPosition(uint32_t id)
{
    return game::ai::ObjectPackedPosition(id);
}
