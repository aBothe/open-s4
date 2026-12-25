/*
 * GfxStaticInit.hpp - what the static initializers of GfxEngine.dll (the table behind 0x18C38004) set up, in C++.
 */
#ifndef S4_GFXSTATICINIT_HPP
#define S4_GFXSTATICINIT_HPP

namespace engine::gfxengine {

class GfxStaticInit {
public:
    /* every object the 21 initializers write. The DLL's own initializers write the DLL's copies; the rebuild's objects
     * live in C++ (GfxVariables.hpp), so the hook install calls this. */
    static void Run();
};

} /* namespace engine::gfxengine */

#endif
