/* game/roles/settlers/PriestSpellEvent_4B7850.hpp - the priest spell event 0x4B7850 (cdecl, three stack arguments; plain ret).
 * Called through the forwarder CFutureEvents::Record::ForwardToGlobal4B7850 (0x4A4E10) with (objectId, arg4, arg5). */
#ifndef S4R_PRIESTSPELLEVENT_4B7850_HPP
#define S4R_PRIESTSPELLEVENT_4B7850_HPP

#include "msvc6.h"

/* 0x4B7850 (cdecl, three stack arguments: objectId, arg4, arg5; plain ret). Returns int32_t in eax.
 * arg4: low byte = player (1-based; the player count is CPlayerManager::NumPlayers), second byte = spell (0..255),
 *       high word = argHighWord. arg5: low word and high word. When the player is out of 1..NumPlayers, returns the count
 *       (the original leaves it in eax) and does nothing else. */
int32_t CC_CDECL S4R_PriestSpellEvent_4B7850(uint32_t objectId, uint32_t playerSpellWord, uint32_t arg5);

#endif
