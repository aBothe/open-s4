/*
 * FpuControl.hpp - the x87 control word of GfxEngine.dll, set through its MSVCRT _controlfp import (slot 0x18C31078).
 * The engine calls _controlfp(0x300, 0x300) (_RC_CHOP under _MCW_RC: fistp truncates) around some float code and
 * restores the old word afterwards.
 */
#ifndef S4R_ENGINE_GFXENGINE_FPUCONTROL_HPP
#define S4R_ENGINE_GFXENGINE_FPUCONTROL_HPP

#include "msvc6.h"

namespace engine::gfxengine {

struct FpuControl {
    static constexpr unsigned kRoundingChop = 0x300; /* _RC_CHOP */
    static constexpr unsigned kRoundingMask = 0x300; /* _MCW_RC */

    /* cdecl (the caller cleans); the result is the old control word */
    static unsigned ControlFp(unsigned value, unsigned mask)
    { return ((unsigned(CC_CDECL *)(unsigned, unsigned))IAT_PTR(0x18C31078))(value, mask); }
};

} /* namespace engine::gfxengine */

#endif
