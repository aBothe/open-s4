/* game/CellRecordPair.hpp - CellRecordPair */
#pragma once

#include <stdint.h>

namespace game::map {

struct CellRecordPair {
    uint32_t key;    /* +0: the key; 0 ends the record */
    uint32_t value;  /* +4: the value that the key maps to */
};

} /* namespace game::map */
