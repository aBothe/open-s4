/* game/EntityAction.hpp - EntityAction, what a moving entity is doing */
#ifndef S4R_GAME_ENTITYACTION_HPP
#define S4R_GAME_ENTITYACTION_HPP

#include <stdint.h>

namespace game {

/* The byte at +0x46 of a moving entity. The names are guesses from what the writers do next: 5 goes with the start of a
   walk, 0x0A with a task done on the spot (with an animation), 0 with a release or idling. */
enum class EntityAction : uint8_t {
    None    = 0,
    Walk    = 5,
    InPlace = 10,
};
static_assert(sizeof(EntityAction) == 1, "the action is one byte");

}

#endif
