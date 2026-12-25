/* game/simulation/CreateVehicle.hpp - 0x46BDC0 (CreateVehicle.cpp): cdecl, six stack arguments, returns the object id in eax.
 * The name is a guess: the object is a vehicle (a warship, a catapult or a cart, by kind). */
#pragma once

#include "msvc6.h"

namespace game::simulation {

/* 0x46BDC0 (cdecl, six stack arguments; ret): allocates the object id (0x475F50), then builds the vehicle of the kind (1 to 5;
 * 0x406 means 5) for the owner, with the owner's record word (0x7D19B4, 0x30 bytes per player) as the sub kind of kinds 1 and 4.
 * Returns the id in every case, also when no object is built (a debug report then). */
uint32_t CreateVehicle(uint32_t pairA, uint32_t pairB, uint32_t owner, uint32_t kindArg, uint32_t productKind, uint32_t weightFlag);

} // namespace game::simulation

/* the hook entry of 0x46BDC0 (cdecl, six stack arguments; ret; the id in eax): game::simulation::CreateVehicle */
uint32_t CC_CDECL S4R_CreateVehicle_46BDC0(uint32_t pairA, uint32_t pairB, uint32_t owner, uint32_t kindArg, uint32_t productKind,
                                           uint32_t weightFlag);
