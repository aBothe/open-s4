/* game/MiniMapCategory.hpp - MiniMapCategory */
#ifndef S4R_GAME_MINIMAPCATEGORY_HPP
#define S4R_GAME_MINIMAPCATEGORY_HPP

#include "msvc6.h"

namespace game {

/* the categories of an object on the minimap. The layer switch of a category is at the index of the category (0x7D1508).
   Other values exist, but their meaning is not known, so they are not named. */
enum class MiniMapCategory : int {
    PlayerColour = 1, /* drawn in the colour of the owner (or of the local player for the flag 0x10000000) */
    Territories = 3,  /* the territories' ground colour: the layer that switches the ground */
};

} /* namespace game */

#endif
