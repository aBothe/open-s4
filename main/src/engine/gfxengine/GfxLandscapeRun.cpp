/*
 * GfxLandscapeRun.cpp - the dispatcher of the landscape draw body. It runs one block at a time: the monolith
 * (0x18C23568..0x18C23ADB, GfxLandscapeBody.cpp) or a range function (GfxLandscapeRange*.cpp), and follows the address
 * each one returns, until one returns 0 (the draw has returned; the value is st.result). No block calls another, so the
 * stack depth is constant (the column loop is a loop here, not a recursion).
 *
 * Owner: none of the classes of the rebuild (a function of GfxEngine's own globals); a free function in the engine namespace.
 */
#include "engine/gfxengine/LandscapeBodyRanges.hpp"

namespace engine::gfxengine {

bool S4R_GfxLandscapeRun(uint32_t addr, LandscapeBodyState &st)
{
    while (addr != 0) {
        if (addr >= 0x18C23568u && addr < 0x18C23ADBu)
            addr = S4R_GfxLandscapeBodyStep(addr, st);
        else if (addr < 0x18C23DB9u)
            addr = S4R_LandscapeRangeA(addr, st);
        else if (addr < 0x18C24203u)
            addr = S4R_LandscapeRangeB(addr, st);
        else if (addr < 0x18C2492Bu)
            addr = S4R_LandscapeRangeC1(addr, st);
        else if (addr < 0x18C24C21u)
            addr = S4R_LandscapeRangeC2(addr, st);
        else
            addr = S4R_LandscapeRangeC3(addr, st);
    }
    return st.result;
}

} // namespace engine::gfxengine
