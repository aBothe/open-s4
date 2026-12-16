/* game/GoodKind.hpp - GoodKind: the good ids of the game. Partial: only the values the rebuild uses. The numbers and names are those of
   the {id, name} tables the exe keeps for its script engine. */
#ifndef S4R_GOODKIND_HPP
#define S4R_GOODKIND_HPP

namespace game::simulation {

enum class GoodKind : int {
    Bread = 0x09,   /* GOOD_BREAD */
    Coal = 0x0A,   /* GOOD_COAL */
    Fish = 0x0B,   /* GOOD_FISH */
    Grain = 0x10,   /* GOOD_GRAIN */
    Ironbar = 0x14,   /* GOOD_IRONBAR */
    Log = 0x16,   /* GOOD_LOG */
    Meat = 0x18,   /* GOOD_MEAT */
    Water = 0x24,   /* GOOD_WATER */
};

}

#endif
