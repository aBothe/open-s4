/* game/CellRecordPair.hpp - CellRecordPair */
#ifndef S4R_GAME_CELLRECORDPAIR_HPP
#define S4R_GAME_CELLRECORDPAIR_HPP

#include "msvc6.h"

namespace game::simulation {

struct CellRecordPair {
    uint32_t key;    /* +0: the key; 0 ends the record */
    uint32_t value;  /* +4: the value that the key maps to */
};

} /* namespace game::simulation */

#endif
