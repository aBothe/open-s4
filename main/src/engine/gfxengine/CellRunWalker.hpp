/*
 * CellRunWalker.hpp - 0x18C027F0 of GfxEngine.dll: a state machine (8 states, jump table at 0x18C02A68) that walks two
 * cursors along a run of cells. The state is kept in globals: the count 0x18C386DC, the state 0x18C386E0 and the cursors
 * 0x18C3B6C0 (A) and 0x18C3B6C4 (B).
 *
 * GUESS: the class name, from what the state machine does (it hands out the first and second value of each step).
 * The original has no name for it.
 */
#ifndef S4R_ENGINE_GFXENGINE_CELLRUNWALKER_HPP
#define S4R_ENGINE_GFXENGINE_CELLRUNWALKER_HPP

#include "s4.h"

namespace engine::gfxengine {

class CellRunWalker {
public:
    /* 0x18C027F0 (cdecl, 3 arguments, ret 0; eax is 0 or 1 at every ret): value != 0 starts a walk of value cells (the
     * cursors are set and the state is 3, both results 0). value == 0 makes one step: the two results are written through
     * first and second, and 1 is returned when the step closes a run, else 0. A state above 7 returns 0 with no change. */
    static uint32_t Step(int32_t *first, int32_t *second, int32_t value);

private:
    static int32_t &Count() { static int32_t value = 1; return value; }     /* 0x18C386DC */
    static int32_t &State() { static int32_t value = 3; return value; }     /* 0x18C386E0 */
    static int32_t &CursorA() { static int32_t value = 0; return value; }   /* 0x18C3B6C0 */
    static int32_t &CursorB() { static int32_t value = 0; return value; }   /* 0x18C3B6C4 */
};

/* hook entry of 0x18C027F0 (cdecl, 3 arguments) */
uint32_t CC_CDECL S4R_CellRunWalker_Step(int32_t *first, int32_t *second, int32_t value);

} // namespace engine::gfxengine

#endif
