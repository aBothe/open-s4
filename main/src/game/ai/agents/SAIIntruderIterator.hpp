/* game/ai/agents/SAIIntruderIterator.hpp - SAIIntruderIterator (namespace game::ai::agents): the scan iterator of the intruder
   combat agent. Init (0x509A40) and Next (0x509A90) are rebuilt in CAIAgentIntruderCombat.cpp; the struct is 0x14 bytes, the room
   of the scan's frame. */
#ifndef S4R_SAIINTRUDERITERATOR_HPP
#define S4R_SAIINTRUDERITERATOR_HPP

#include "game/PlayerTeams.hpp"
#include "msvc6.h"

namespace game::ai::agents {

/* node is the player's node (table 0x8076DC, 32 bytes a node from 0x8078B0): its dwords are object ids, and a zero dword ends it.
   cursor is the dword index in node: -1 at the start when the first dword is not zero, else 0. current is the id last found: 0 at
   the start, -1 when the scan has ended. */
struct SAIIntruderIterator {
    uint8_t  *node;         /* +0x00: the player's node (dwords of object ids) */
    uint32_t  kind;         /* +0x04: the kind argument */
    uint32_t  value;        /* +0x08: the third argument (the owner's sector number in the scan) */
    int32_t   cursor;       /* +0x0C: the dword index in node (advanced by Next) */
    int32_t   current;      /* +0x10: the id last found (signed; negative when the scan has ended) */

    /* 0x509A40 (thiscall, three stack arguments: playerId, kind, value; ret 0xC; returns this in eax). The player id argument is not
       read by the original. */
    SAIIntruderIterator *Init(uint32_t playerId, uint32_t kind, uint32_t value);
    /* the dword of the table 0x8076DC for the player: the team table of the other code (CPlayerManager::Team), read here as
       the index of the player's node (0x8078B0 + 32 * index). The name is a guess from the use. */
    static uint32_t PlayerNodeIndex(uint32_t player) { return static_cast<uint32_t>(::game::PlayerTeams::State().team[player]); }
    /* 0x509A90 (thiscall, one stack argument (the id out pointer); ret 4; returns al): the next object of the scan. Writes the id
       and returns true when one is found; otherwise writes 0 and returns false. */
    bool Next(uint32_t *id);
};

} /* namespace game::ai::agents */

static_assert(sizeof(game::ai::agents::SAIIntruderIterator) == 0x14, "SAIIntruderIterator is 0x14 bytes");
static_assert(offsetof(game::ai::agents::SAIIntruderIterator, node) == 0x00, "SAIIntruderIterator layout");
static_assert(offsetof(game::ai::agents::SAIIntruderIterator, value) == 0x08, "SAIIntruderIterator layout");
static_assert(offsetof(game::ai::agents::SAIIntruderIterator, cursor) == 0x0C, "SAIIntruderIterator layout");
static_assert(offsetof(game::ai::agents::SAIIntruderIterator, current) == 0x10, "SAIIntruderIterator layout");

/* hook entry point (CAIAgentIntruderCombat.cpp; thiscall, one stack argument; ret 4) */
uint8_t CC_THISCALL S4R_SAIIntruderIterator_Next(void *iter, uint32_t *id); /* 0x509A90 */

#endif
