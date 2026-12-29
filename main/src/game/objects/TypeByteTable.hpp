/* game/objects/TypeByteTable.hpp - the byte table at 0x72E0B4, one byte per type number: the settler flags or'ed into a
   settler of that type (CShamanRole, CSettler) and the class of each statistic kind (CStatistic_Count, the same bytes). */
#ifndef S4R_TYPEBYTETABLE_HPP
#define S4R_TYPEBYTETABLE_HPP

#include <stdint.h>
#include "game/roles/SettlerTables.hpp"

namespace game::simulation {

struct TypeByteTable {
    /* 0x72E0B4 (bytes, by type number) */
    static const uint8_t *Entries() { return game::roles::SettlerTables::Instance().typeFlags; }
};

} /* namespace game::simulation */

#endif
