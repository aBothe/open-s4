/* game/roles/settlers/CTowerSoldier.hpp - CTowerSoldier (RTTI, vtable 0x5C9A1C), a settler role: its slot 4 is the
   settler-role base step 0x458F20. Only its four stub slots (23 to 26) are rebuilt here; the other own slots are not. */
#ifndef S4R_CTOWERSOLDIER_HPP
#define S4R_CTOWERSOLDIER_HPP

#include "msvc6.h"

/* CTowerSoldier.cpp */

namespace game {
namespace roles {
namespace settlers {

class CTowerSoldier {
public:
    /* 0x444AE0 (thiscall, no arguments; ret 0): virtual slot 23, returns 0 (the name is a guess from the result) */
    uint32_t ReturnZero();

    /* 0x444AF0 (thiscall, one argument; ret 4): virtual slot 24, returns 0 (the argument is not used) */
    uint32_t ReturnZero24(int unused);

    /* 0x444B00 (thiscall, one argument; ret 4): virtual slot 25, returns 0 (the argument is not used) */
    uint32_t ReturnZero25(int unused);

    /* 0x444B10 (thiscall, one argument; ret 4): virtual slot 26, returns 0 (the argument is not used) */
    uint32_t ReturnZero26(int unused);
};

}
}
}

/* the hook entries (thiscall) */
uint32_t CC_THISCALL S4R_CTowerSoldier_ReturnZero(game::roles::settlers::CTowerSoldier *self);
uint32_t CC_THISCALL S4R_CTowerSoldier_ReturnZero24(game::roles::settlers::CTowerSoldier *self, int unused);
uint32_t CC_THISCALL S4R_CTowerSoldier_ReturnZero25(game::roles::settlers::CTowerSoldier *self, int unused);
uint32_t CC_THISCALL S4R_CTowerSoldier_ReturnZero26(game::roles::settlers::CTowerSoldier *self, int unused);

#endif
