/* game/MineralResourceLevel.hpp - the "Mineral Resources" setting of the random map screen (coal, ore and the like in the
   generated map; the starter goods are StartResourceLevel). The values are the generator's. */
#pragma once

#include <stdint.h>

namespace game {

enum class MineralResourceLevel : uint32_t { Low = 5, Medium = 10, High = 15 };

}
