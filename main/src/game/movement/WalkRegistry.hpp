/* game/movement/WalkRegistry.hpp - WalkRegistry */
#ifndef S4R_GAME_MOVEMENT_WALKREGISTRY_HPP
#define S4R_GAME_MOVEMENT_WALKREGISTRY_HPP

#include "msvc6.h"
#include "game/map/MapPosition.hpp"
#include "game/simulation/ObjectProperties.hpp"

namespace game::movement {

/* The registry: every function takes the object's properties. The bodies are the original's (see CWalking.cpp). */
struct WalkRegistry {
    static void Register(simulation::ObjectProperties &w, game::map::MapPosition pos);
    static void Unregister(simulation::ObjectProperties &w, game::map::MapPosition pos);
    static void UnregisterIfListed(simulation::ObjectProperties &w);
    static void Reregister(simulation::ObjectProperties &w);
    static void UpdateRegistration(simulation::ObjectProperties &w, game::map::MapPosition pos);
};

} /* namespace game::movement */

#endif
