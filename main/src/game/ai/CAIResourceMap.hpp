/* game/ai/CAIResourceMap.hpp - the AI's resource map: the blocks of 16 by 16 cells over the map (the block count is the map width
   shifted right by 4, the grid is n by n blocks). No RTTI: the class name is a guess from the source file named in the debug
   report of its init (AI_ResourceMap.cpp, the message "CInit(): Invalid map width or height!").
   The globals it sets (the names are not known yet; the addresses are the original's):
     0x6829A8 (read): the map width in cells;
     0x7DA8D8 .. 0x7DA918: 16 dwords and a word, cleared;
     0x7DA91C: the map width (a copy);
     0x7DA928 .. 0x805E28: 0xAD40 dwords, cleared (the table of the blocks);
     0x805E28: ceil((n * n + 0x2F) / 48), n = the block count;
     0x805E2C: -1;
     0x805E3C: the block count n (the same global the cell-weight move reads as its column limit);
     0x805EB4, 0x805EB8, 0x805EBC: 0;
     0x805EC0: 1 when the init has finished (0 after Stop).
   Rebuilt: Init (0x50E280), Stop (0x50E880: the reset of 0x805EC0, called by CAIMain::Stop), SetupConstants (0x50DFD0: the
   constants at 0x805E74 .. 0x805E98). The callees 0x50E390 and 0x50E430 (the per-block passes of the first and second loop) and
   0x50E530 and 0x50E6A0 (the test and the work of the first loop) stay original. */
#ifndef S4R_CAIRESOURCEMAP_HPP
#define S4R_CAIRESOURCEMAP_HPP

#include "msvc6.h"

namespace game::ai {

class CAIResourceMap {
public:
    /* 0x50E280 (cdecl, no arguments, ret 0): the reset of the globals above, the block count from the width, and the two passes
     * over the blocks (see the .cpp). A width above 0x400, or not a multiple of 16, is reported to BB_Support and stops the init
     * (the breakpoint after a report that answers 1 is kept). Static: it does not use this. */
    static void Init();
    /* 0x50E880 (cdecl, no arguments, ret 0): clears the ready flag 0x805EC0. Called by CAIMain::Stop. Static. */
    static void Stop();
    /* 0x50DFD0 (cdecl, no arguments, ret 0): the constants at 0x805E74 .. 0x805E98. Static. */
    static void SetupConstants();
};

}

/* hook entry points (CAIResourceMap.cpp) */
void CC_CDECL S4R_CAIResourceMap_Init();           /* 0x50E280 (ret 0) */
void CC_CDECL S4R_CAIResourceMap_Stop();           /* 0x50E880 (ret 0) */
void CC_CDECL S4R_CAIResourceMap_SetupConstants(); /* 0x50DFD0 (ret 0) */

#endif
