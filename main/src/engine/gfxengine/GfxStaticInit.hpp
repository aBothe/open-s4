/*
 * GfxStaticInit.hpp - what the static initializers of GfxEngine.dll (the table behind 0x18C38004) set up, in C++.
 */
#ifndef S4_GFXSTATICINIT_HPP
#define S4_GFXSTATICINIT_HPP

namespace engine::gfxengine {

class GfxStaticInit {
public:
    /* every object the 21 initializers write, in the order of the table */
    static void Run();
    /* the initializers of the objects that now live in C++; needed in every run, wiped or not */
    static void InitMoved();
    /* the test of S4REBUILD_GFXWIPE: zeroes those objects, as the loader leaves them, and runs Run() */
    static void RebuildFromZero();
};

} /* namespace engine::gfxengine */

#endif
