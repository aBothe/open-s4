/**
 * @file CDecoObjects.cpp
 * @brief CDecoObjects (guess: no RTTI; the deco object manager at 0x682A38): the hook thunks of the pool's alloc 0x40DCD0 and free 0x40DD40
 * @details
 *   Both are util::BlockPool::AllocBlock / FreeBlock on the manager's pool (the "Sizes mismatch." check, refill and debug mark; the debug unmark); see util/BlockPool.hpp.
 */

#include "game/CDecoObjects.hpp"

void CC_CDECL S4R_CDecoObjects_FreeBlock(void *block) { game::simulation::CDecoObjects::FreeBlock(block); }
void *CC_CDECL S4R_CDecoObjects_AllocBlock(int size) { return game::simulation::CDecoObjects::AllocBlock(size); }
