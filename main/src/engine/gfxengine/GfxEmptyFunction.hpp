/*
 * GfxEmptyFunction.hpp - 0x18C03250 of GfxEngine.dll: a function that is a single ret (cdecl, no arguments). It is the
 * jump target of the stub at 0x18C03240 (jmp 0x18C03250; the stub itself is not ported).
 *
 * GUESS: the class name. The original has no name for it and its owner is not known.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXEMPTYFUNCTION_HPP
#define S4R_ENGINE_GFXENGINE_GFXEMPTYFUNCTION_HPP

#include "msvc6.h"

namespace engine::gfxengine {

class GfxEmptyFunction {
public:
    /* 0x18C03250 (cdecl, ret 0): does nothing. The original does not change eax either; C++ cannot promise that for a
     * void function, so a caller must not read eax after it. */
    static void Run();
};

/* hook entry of 0x18C03250 (cdecl, no arguments) */
void CC_CDECL S4R_GfxEmptyFunction_Run();

} // namespace engine::gfxengine

#endif
