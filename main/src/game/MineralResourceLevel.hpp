/* game/MineralResourceLevel.hpp - the "Mineral Resources" setting of the random map screen (coal, ore and the like in the
   generated map; the starter goods are StartResourceLevel). The values are the generator's. */
#ifndef S4R_GAME_MINERALRESOURCELEVEL_HPP
#define S4R_GAME_MINERALRESOURCELEVEL_HPP

#include <stdint.h>

namespace game {

enum class MineralResourceLevel : uint32_t { Low = 5, Medium = 10, High = 15 };

}

#endif
