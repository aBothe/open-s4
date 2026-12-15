/* game/map/CTiling.hpp - the game's tiling object, the pointer at 0x5F916C (named CTiling in the notes of CGameRun and the
   dark tribe; no RTTI check yet, the name is a guess). Used here only for its vtable slot 8 (0x522F50), the neighbour test. */
#ifndef S4R_GAME_CTILING_HPP
#define S4R_GAME_CTILING_HPP

#include "msvc6.h"

namespace game::map {

class CTiling {
public:
    /* the object the pointer at 0x5F916C holds (read on every call; a test may replace it) */
    static CTiling *Current() { return *reinterpret_cast<CTiling *const *>(0x005F916C); }

    /* vtable slot 8 (thiscall, four arguments (x, y) and the neighbour (nx, ny); ret 0x10): true when the neighbour is accepted */
    bool AcceptsNeighbour(int32_t x, int32_t y, int32_t nx, int32_t ny)
    {
        typedef bool (CC_THISCALL *Fn)(CTiling *, int32_t, int32_t, int32_t, int32_t);
        return reinterpret_cast<Fn>(VFUNC(this, 8))(this, x, y, nx, ny);
    }
};

} /* namespace game::map */

#endif
