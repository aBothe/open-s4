/* game/simulation/PlaceSettlerNearBuilding.hpp - 0x426C20: one settler of kind k + 0x1D is placed at the first free neighbour of a
   building's second point (stdcall, two stack arguments: the building id and k; ret 8). The name is a guess from the callers
   (CBuildingLists::LoadChunkRecords 0x426AD0 and the nearby site search 0x424A10 call it per building, for k in 0 to 8). */
#ifndef S4R_GAME_SIMULATION_PLACESETTLERNEARBUILDING_HPP
#define S4R_GAME_SIMULATION_PLACESETTLERNEARBUILDING_HPP

#include "msvc6.h"

/* PlaceSettlerNearBuilding.cpp (hook entry point; the rebuilt code of 0x426C20) */
void CC_STDCALL S4R_PlaceSettlerNearBuilding(uint32_t buildingId, uint32_t k); /* 0x426C20 (ret 8) */

#endif
