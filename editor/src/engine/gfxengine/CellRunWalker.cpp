/*
 * CellRunWalker.cpp - 0x18C027F0 (rebuilt): CellRunWalker::Step, see CellRunWalker.hpp. The state machine is ported
 * state by state; the fall-throughs of the original (state 1 and 3, 5 and 7 when the count is 1) are the helpers below.
 * Every ret of the original leaves eax at 0, or at 1 on the closing path (the value returned).
 */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/CellRunWalker.hpp"

namespace engine::gfxengine {

namespace {

/* state 2 (and state 1 when the count is 1): the first cursor goes down, then the run closes when it reaches 0 */
uint32_t CloseRun(int32_t *first, int32_t *second, int32_t n, int32_t &state, int32_t &count, int32_t &cursorA,
                  int32_t &cursorB)
{
    cursorA = cursorA - 1;
    *first = cursorA;
    *second = n;
    if (cursorA != 0)
        return 0;
    state = 2 + 1;
    count = n + 1;
    cursorB = cursorB + 1;
    return 1;
}

/* state 4 (and state 3 when the count is 1) */
uint32_t StateFour(int32_t *first, int32_t *second, int32_t n, int32_t &state)
{
    *first = -n;
    *second = 0;
    state = state + 1;
    return 0;
}

/* state 6 (and state 5 when the count is 1) */
uint32_t StateSix(int32_t *first, int32_t *second, int32_t n, int32_t &state, int32_t &cursorA)
{
    *first = cursorA - n;
    cursorA = cursorA + 1;
    *second = -n;
    if (cursorA != n + 1)
        return 0;
    state = state + 1;
    cursorA = n + 2;
    return 0;
}

/* state 0 (and state 7 when the count is 1): the first step of a run; the state goes on to 1 */
uint32_t StateZero(int32_t *first, int32_t *second, int32_t n, int32_t &state, int32_t &cursorA)
{
    *first = n;
    *second = 0;
    cursorA = cursorA - 1;
    state = state + 1;
    return 0;
}

} /* namespace */

uint32_t CellRunWalker::Step(int32_t *first, int32_t *second, int32_t value)
{
    int32_t &count = Count();
    int32_t &state = State();
    int32_t &cursorA = CursorA();
    int32_t &cursorB = CursorB();

    if (value != 0) {
        count = value;
        cursorA = 0;
        cursorB = value - 1;
        state = 3;
        *first = 0;
        *second = 0;
        return 0;
    }

    if (static_cast<uint32_t>(state) > 7)
        return 0;

    const int32_t n = count;
    switch (state) {
    case 0:
        return StateZero(first, second, n, state, cursorA);

    case 1:
        if (n == 1) {
            state = 2;
            return CloseRun(first, second, n, state, count, cursorA, cursorB);
        }
        cursorB = cursorB + 1;
        *second = cursorB;
        *first = cursorA - 1; /* the first cursor itself is not changed here */
        if (cursorB + 1 < n)
            return 0;
        state = state + 1;
        return 0;

    case 2:
        return CloseRun(first, second, n, state, count, cursorA, cursorB);

    case 3:
        if (n == 1) {
            state = 4;
            return StateFour(first, second, n, state);
        }
        *second = cursorB;
        cursorB = cursorB - 1;
        *first = cursorA + cursorB + 1 - n; /* the cursor B before this step, as the original adds it */
        if (cursorB != 0)
            return 0;
        state = state + 1;
        return 0;

    case 4:
        return StateFour(first, second, n, state);

    case 5:
        if (n == 1) {
            state = 6;
            return StateSix(first, second, n, state, cursorA);
        }
        cursorB = cursorB - 1;
        *second = cursorB;
        *first = cursorA - n;
        if (cursorB - 1 != -n)
            return 0;
        state = state + 1;
        return 0;

    case 6:
        return StateSix(first, second, n, state, cursorA);

    case 7:
        if (n == 1) {
            state = 0;
            return StateZero(first, second, n, state, cursorA);
        }
        *second = cursorB;
        cursorB = cursorB + 1;
        *first = cursorB + n - 1;
        if (cursorB != 0)
            return 0;
        state = 0;
        return 0;

    default:
        return 0;
    }
}

uint32_t CC_CDECL S4R_CellRunWalker_Step(int32_t *first, int32_t *second, int32_t value)
{
    return CellRunWalker::Step(first, second, value);
}

} /* namespace engine::gfxengine */
