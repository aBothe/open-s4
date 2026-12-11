/* game/movement/astar/CAStar64SelfTest.hpp - a self-test of the rebuilt window search (CAStar64.cpp) on a synthetic 64x64 map.
   Started by the DLL when the environment variable S4REBUILD_SELFTEST is "astar" (see dllmain.cpp). It replaces the map
   tables the callbacks read (blocked bytes, cost words, level bytes, the width) and puts the old pointers back afterwards.
   The checks: an open map (the path must replay from the start to the goal through passable cells, in at most 16 steps),
   a wall with a gap (the path must go around it), a blocked goal (no path), and two positions too far apart for the window. */
#ifdef S4R_TESTS

#ifndef S4R_CASTAR64SELFTEST_HPP
#define S4R_CASTAR64SELFTEST_HPP

#include "msvc6.h"

namespace game::movement {

/* runs the checks and logs each result with S4R_Log; returns the number of failed checks */
int CAStar64SelfTest();

}

#endif

#endif /* S4R_TESTS */
