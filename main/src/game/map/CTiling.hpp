/* game/map/CTiling.hpp - the game's tiling object, the pointer at 0x5F916C (named CTiling in the notes of CGameRun and the
   dark tribe; no RTTI check yet, the name is a guess). Its vtable slots used so far are named by use below (guesses). */
#ifndef S4R_GAME_CTILING_HPP
#define S4R_GAME_CTILING_HPP

#include "msvc6.h"

namespace game::map {

class CTiling {
public:
    /* the object the pointer at 0x5F916C holds (read on every call; a test may replace it) */
    static CTiling *Current() { return *reinterpret_cast<CTiling *const *>(0x005F916C); }

    /* vtable slot 2 (thiscall, no arguments): the per-tick update (CGameRun::Run calls it) */
    void Update()
    {
        typedef void (CC_THISCALL *Fn)(CTiling *);
        reinterpret_cast<Fn>(VFUNC(this, 2))(this);
    }

    /* vtable slot 13 (thiscall, no arguments): the total land count the statistic divides by; the animal manager scales its
       animal cap with it (the name is a guess from those two uses) */
    int LandTotal()
    {
        typedef int (CC_THISCALL *Fn)(CTiling *);
        return reinterpret_cast<Fn>(VFUNC(this, 13))(this);
    }

    /* vtable slot 15 (thiscall, the player number 1..): the land count of that player (CStatistic::UpdateLand; a guess from that use) */
    int PlayerLand(int player)
    {
        typedef int (CC_THISCALL *Fn)(CTiling *, int);
        return reinterpret_cast<Fn>(VFUNC(this, 15))(this, player);
    }

    /* vtable slot 8 (thiscall, four arguments (x, y) and the neighbour (nx, ny); ret 0x10): true when the neighbour is accepted */
    bool AcceptsNeighbour(int32_t x, int32_t y, int32_t nx, int32_t ny)
    {
        typedef bool (CC_THISCALL *Fn)(CTiling *, int32_t, int32_t, int32_t, int32_t);
        return reinterpret_cast<Fn>(VFUNC(this, 8))(this, x, y, nx, ny);
    }
};

} /* namespace game::map */

#endif
